using System;
using System.Collections.Generic;
using System.IO;
using System.IO.Compression;
using System.Net;
using System.Reflection;
using System.Security.Cryptography;
using System.Text;
using System.Web.Script.Serialization;

internal static class Packages
{
    internal const string Repository = "Manixpcshot/vice-city-trainer";
    internal const string Payload = "ViceCityTrainer-Payload.zip";
    private const int MaxDownload = 16 * 1024 * 1024;
    private static readonly string[] Files = {
        "mods/VodkaTrainer.asi", "mods/ViceHook.dll", "xinput1_4.dll",
        "mods/ViceCityTrainerData/LICENSES.txt"
    };

    internal sealed class SetupError : Exception
    {
        internal readonly string Key;
        internal SetupError(string key) : base(key) { Key = key; }
    }

    internal static string ReadVersion()
    {
        using (var stream = Resource("setup.version"))
        using (var reader = new StreamReader(stream)) return reader.ReadToEnd().Trim();
    }

    internal static Stream Resource(string name)
    {
        var stream = Assembly.GetExecutingAssembly().GetManifestResourceStream(name);
        if (stream == null) throw new SetupError("invalid");
        return stream;
    }

    private static byte[] ReadLimited(Stream stream, int limit)
    {
        using (var buffer = new MemoryStream())
        {
            var bytes = new byte[16384];
            int count;
            while ((count = stream.Read(bytes, 0, bytes.Length)) != 0)
            {
                if (buffer.Length + count > limit) throw new SetupError("invalid");
                buffer.Write(bytes, 0, count);
            }
            return buffer.ToArray();
        }
    }

    private static bool TrustedHost(Uri uri)
    {
        return uri.Scheme == "https" && uri.IsDefaultPort && String.IsNullOrEmpty(uri.UserInfo) &&
            (uri.Host == "api.github.com" || uri.Host == "github.com" ||
             uri.Host.EndsWith(".githubusercontent.com", StringComparison.OrdinalIgnoreCase));
    }

    private static byte[] Get(Uri uri, int limit)
    {
        for (int redirects = 0; redirects < 5; redirects++)
        {
            if (!TrustedHost(uri)) throw new SetupError("invalid");
            var request = (HttpWebRequest)WebRequest.Create(uri);
            request.UserAgent = "ViceCityTrainer-Setup/1.0";
            request.AllowAutoRedirect = false;
            request.Timeout = 20000;
            request.ReadWriteTimeout = 20000;
            using (var response = (HttpWebResponse)request.GetResponse())
            {
                int status = (int)response.StatusCode;
                if (status >= 300 && status < 400)
                {
                    var redirect = response.Headers["Location"];
                    if (String.IsNullOrWhiteSpace(redirect)) throw new SetupError("network");
                    uri = new Uri(uri, redirect);
                    continue;
                }
                if (status != 200) throw new SetupError("network");
                if (response.ContentLength > limit) throw new SetupError("invalid");
                using (var stream = response.GetResponseStream()) return ReadLimited(stream, limit);
            }
        }
        throw new SetupError("network");
    }

    internal static byte[] Offline()
    {
        using (var stream = Resource("setup.payload")) return ReadLimited(stream, MaxDownload);
    }

    internal static byte[] Online()
    {
        ServicePointManager.SecurityProtocol = SecurityProtocolType.Tls12;
        var api = new Uri("https://api.github.com/repos/" + Repository + "/releases/latest");
        var raw = Get(api, 1024 * 1024);
        var release = new JavaScriptSerializer().DeserializeObject(Encoding.UTF8.GetString(raw))
            as Dictionary<string, object>;
        if (release == null || !release.ContainsKey("assets")) throw new SetupError("noRelease");
        var assets = release["assets"] as object[];
        if (assets == null) throw new SetupError("noRelease");
        var file = Asset(assets, Payload);
        var checksum = Asset(assets, Payload + ".sha256");
        string expected = Encoding.ASCII.GetString(Get(checksum, 512)).Trim().Split(' ', '\t')[0];
        var bytes = Get(file, MaxDownload);
        using (var sha = SHA256.Create())
        {
            string actual = BitConverter.ToString(sha.ComputeHash(bytes)).Replace("-", "");
            if (!String.Equals(expected, actual, StringComparison.OrdinalIgnoreCase))
                throw new SetupError("checksum");
        }
        return bytes;
    }

    private static Uri Asset(object[] assets, string name)
    {
        foreach (var value in assets)
        {
            var asset = value as Dictionary<string, object>;
            if (asset == null || !asset.ContainsKey("name") || (string)asset["name"] != name ||
                !asset.ContainsKey("browser_download_url")) continue;
            var uri = new Uri((string)asset["browser_download_url"]);
            var prefix = "/" + Repository + "/releases/download/";
            if (uri.Host != "github.com" || !uri.AbsolutePath.StartsWith(prefix, StringComparison.OrdinalIgnoreCase))
                throw new SetupError("invalid");
            return uri;
        }
        throw new SetupError("noRelease");
    }

    internal static string Folder(string path)
    {
        if (String.IsNullOrWhiteSpace(path)) throw new SetupError("folder");
        var full = Path.GetFullPath(path.Trim());
        if (!Directory.Exists(full) || !File.Exists(Path.Combine(full, "vodka.exe")))
            throw new SetupError("folder");
        return full;
    }

    internal static string Verify(byte[] payload)
    {
        using (var zip = new ZipArchive(new MemoryStream(payload), ZipArchiveMode.Read))
        {
            foreach (var path in Files) Entry(zip, path);
            var version = zip.GetEntry("VERSION");
            if (version == null || version.Length > 40) throw new SetupError("invalid");
            using (var reader = new StreamReader(version.Open()))
            {
                var value = reader.ReadToEnd().Trim();
                if (String.IsNullOrEmpty(value) || !System.Text.RegularExpressions.Regex.IsMatch(value, @"^[0-9]+\.[0-9]+\.[0-9]+$"))
                    throw new SetupError("invalid");
                return value;
            }
        }
    }

    private static ZipArchiveEntry Entry(ZipArchive zip, string name)
    {
        var entry = zip.GetEntry(name);
        if (entry == null || entry.Length <= 0 || entry.Length > MaxDownload) throw new SetupError("invalid");
        return entry;
    }

    private sealed class Change
    {
        internal string Path, Backup;
    }

    internal static string Install(string folder, byte[] payload)
    {
        folder = Folder(folder);
        var version = Verify(payload);
        var scratch = Path.Combine(folder, ".vice-setup-" + Guid.NewGuid().ToString("N"));
        var changes = new List<Change>();
        bool rollbackFailed = false;
        Directory.CreateDirectory(scratch);
        try
        {
            using (var zip = new ZipArchive(new MemoryStream(payload), ZipArchiveMode.Read))
            {
                for (int i = 0; i < Files.Length; i++)
                {
                    var stage = Path.Combine(scratch, i + ".new");
                    using (var input = Entry(zip, Files[i]).Open())
                    using (var output = File.Create(stage)) input.CopyTo(output);
                }
            }

            for (int i = 0; i < Files.Length; i++)
            {
                string target = Path.Combine(folder, Files[i].Replace('/', '\\'));
                bool exists = File.Exists(target);
                // Keep another mod's loader or existing ViceHook intact.
                if (exists && (i == 1 || i == 2)) continue;
                string backup = exists ? Path.Combine(scratch, i + ".backup") : null;
                string stage = Path.Combine(scratch, i + ".new");
                Directory.CreateDirectory(Path.GetDirectoryName(target));
                if (exists) File.Replace(stage, target, backup);
                else File.Move(stage, target);
                changes.Add(new Change { Path = target, Backup = backup });
            }
        }
        catch
        {
            for (int i = changes.Count - 1; i >= 0; i--)
            {
                var change = changes[i];
                try
                {
                    if (change.Backup != null) File.Replace(change.Backup, change.Path, null);
                    else File.Delete(change.Path);
                }
                catch { rollbackFailed = true; }
            }
            if (rollbackFailed) throw new IOException("Recovery files: " + scratch);
            throw;
        }
        finally
        {
            if (!rollbackFailed)
            {
                try { Directory.Delete(scratch, true); } catch (IOException) { } catch (UnauthorizedAccessException) { }
            }
        }
        return version;
    }
}
