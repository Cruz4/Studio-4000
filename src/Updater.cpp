#include "Updater.h"

#include <JuceHeader.h>
#include <juce_cryptography/juce_cryptography.h>
#include <windows.h>
#include <atomic>

namespace s3
{
namespace
{
constexpr const char* releaseApi = "https://api.github.com/repos/Cruz4/Studio-4000/releases/latest";
constexpr const char* downloadPrefix = "https://github.com/Cruz4/Studio-4000/releases/download/";

std::atomic<bool> busy { false };

bool isSha (const juce::String& value)
{
    return value.length() == 40 && value.containsOnly ("0123456789abcdef");
}

juce::String localCommit()
{
    const auto text = juce::File::getSpecialLocation (juce::File::currentApplicationFile)
                          .getSiblingFile ("version.json").loadFileAsString();
    return juce::JSON::parse (text)["commit"].toString().trim().toLowerCase();
}

juce::String readBody (const juce::URL& url, int timeoutMs)
{
    const auto options = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
                             .withConnectionTimeoutMs (timeoutMs)
                             .withNumRedirectsToFollow (5)
                             .withExtraHeaders ("User-Agent: Studio4000\r\nAccept: application/vnd.github+json\r\n");

    if (auto stream = url.createInputStream (options))
        return stream->readEntireStreamAsString();

    return {};
}

bool downloadTo (const juce::URL& url, const juce::File& dest)
{
    const auto options = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
                             .withConnectionTimeoutMs (20000)
                             .withNumRedirectsToFollow (5)
                             .withExtraHeaders ("User-Agent: Studio4000\r\nAccept: application/octet-stream\r\n");

    auto stream = url.createInputStream (options);

    if (stream == nullptr)
        return false;

    dest.deleteFile();
    juce::FileOutputStream out (dest);

    if (! out.openedOk())
        return false;

    out.writeFromInputStream (*stream, -1);
    out.flush();
    return dest.getSize() > 1000000;
}

bool matchesReleaseDigest (const juce::File& file, const juce::String& digest)
{
    return digest.length() == 71 && digest.startsWith ("sha256:")
        && file.existsAsFile() && file.getSize() > 0
        && juce::SHA256 (file).toHexString() == digest.substring (7);
}

bool launchHelper (const juce::File& script)
{
    // The command text has to outlive toWideCharPointer(). A temporary String here
    // was already freed, so the helper process started with a blank command and the
    // app quit without ever coming back.
    //
    // cmd's start detaches the helper from this process. A direct child is destroyed
    // when the app exits, so the copy never ran and the window just disappeared.
    const juce::String command = "cmd.exe /d /c start \"\" /b powershell.exe -NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File \""
                                 + script.getFullPathName() + "\"";
    std::wstring writable (command.toWideCharPointer());

    STARTUPINFOW si {};
    si.cb = sizeof (si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION pi {};

    if (! CreateProcessW (nullptr, writable.data(), nullptr, nullptr, FALSE,
                          CREATE_NO_WINDOW | DETACHED_PROCESS | CREATE_NEW_PROCESS_GROUP,
                          nullptr, nullptr, &si, &pi))
        return false;

    CloseHandle (pi.hThread);
    CloseHandle (pi.hProcess);
    return true;
}
}

UpdateState finish (UpdateState state)
{
    busy = false;
    return state;
}

UpdateState stagePublishedUpdate()
{
    if (busy.exchange (true))
        return UpdateState::busy;

    const auto exe = juce::File::getSpecialLocation (juce::File::currentApplicationFile);
    const auto home = exe.getParentDirectory();

    // Published copies carry version.json. The build tree does not get replaced out from under a compile.
    if (! home.getChildFile ("version.json").existsAsFile()
        || home.getFullPathName().containsIgnoreCase ("Studio4000_artefacts"))
        return finish (UpdateState::skipped);

    if (! home.hasWriteAccess())
        return finish (UpdateState::failed);

    const auto body = readBody (juce::URL (releaseApi), 8000);

    if (body.isEmpty())
        return finish (UpdateState::offline);

    const auto release = juce::JSON::parse (body);
    auto remote = release["tag_name"].toString().trim().toLowerCase();

    if (! remote.startsWith ("b-") || ! isSha (remote.substring (2)))
        return finish (UpdateState::failed);

    remote = remote.substring (2);
    if (remote == localCommit())
        return finish (UpdateState::current);

    // Only GitHub Actions publications with locked release assets are eligible.
    if (! static_cast<bool> (release["immutable"])
        || release["author"]["id"].toString() != "41898282")
        return finish (UpdateState::failed);

    const auto updateRoot = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Studio4000Update");

    // A copy that failed once must not quit the app on every later click.
    if (updateRoot.getChildFile ("skip-" + remote).existsAsFile())
        return finish (UpdateState::current);

    juce::String assetUrl, digest;
    if (auto* assets = release["assets"].getArray())
    {
        for (const auto& asset : *assets)
        {
            const auto name = asset["name"].toString();
            const auto url = asset["browser_download_url"].toString();

            if (name.startsWith ("Studio4000-") && name.endsWith ("-win64.zip")
                && name.containsOnly ("Studio0123456789-.winzp")
                && url == juce::String (downloadPrefix) + "b-" + remote + "/" + name)
            {
                if (assetUrl.isNotEmpty())
                    return finish (UpdateState::failed);
                assetUrl = url;
                digest = asset["digest"].toString();
            }
        }
    }

    if (assetUrl.isEmpty())
        return finish (UpdateState::failed);

    const auto work = updateRoot.getChildFile (remote + "-" + juce::Uuid().toString());
    if (work.createDirectory().failed())
        return finish (UpdateState::failed);
    const auto zipFile = work.getChildFile ("update.zip");

    if (! downloadTo (juce::URL (assetUrl), zipFile) || ! matchesReleaseDigest (zipFile, digest))
    {
        work.deleteRecursively();
        return finish (UpdateState::failed);
    }

    juce::ZipFile zip (zipFile);
    juce::String packagedCommit;
    bool hasExe = false;

    for (int i = 0; i < zip.getNumEntries(); ++i)
    {
        const auto name = zip.getEntry (i)->filename.replaceCharacter ('\\', '/');

        if (name.endsWithIgnoreCase ("Studio 4000.exe"))
            hasExe = true;

        if (name.endsWithIgnoreCase ("version.json"))
        {
            std::unique_ptr<juce::InputStream> entry (zip.createStreamForEntry (i));

            if (entry != nullptr)
                packagedCommit = juce::JSON::parse (entry->readEntireStreamAsString())["commit"].toString().trim().toLowerCase();
        }
    }

    if (! hasExe || packagedCommit != remote)
    {
        work.deleteRecursively();
        return finish (UpdateState::failed);
    }

    const auto unpack = work.getChildFile ("unpack");
    if (zip.uncompressTo (unpack).failed())
    {
        work.deleteRecursively();
        return finish (UpdateState::failed);
    }
    const auto found = unpack.findChildFiles (juce::File::findFiles, true, "Studio 4000.exe");

    if (found.isEmpty())
    {
        work.deleteRecursively();
        return finish (UpdateState::failed);
    }

    const auto source = found.getFirst().getParentDirectory();
    const auto script = work.getChildFile ("apply.ps1");
    const auto quote = [] (const juce::String& path) { return path.replace ("'", "''"); };
    const auto pid = (int) GetCurrentProcessId();

    const auto skip = updateRoot.getChildFile ("skip-" + remote);
    const auto log = updateRoot.getChildFile ("apply.log");
    script.replaceWithText (
        "$ErrorActionPreference = 'Continue'\r\n"
        "$log = '" + quote (log.getFullPathName()) + "'\r\n"
        "function Note([string]$m) { Add-Content -Path $log -Value ((Get-Date -Format o) + ' ' + $m) }\r\n"
        "Note 'helper start'\r\n"
        "Wait-Process -Id " + juce::String (pid) + " -ErrorAction SilentlyContinue\r\n"
        "$code = 16\r\n"
        "foreach ($attempt in 1..20) {\r\n"
        "  & robocopy '" + quote (source.getFullPathName()) + "' '" + quote (home.getFullPathName()) + "' /E /R:1 /W:1 /NFL /NDL /NJH /NJS\r\n"
        "  $code = $LASTEXITCODE\r\n"
        "  if ($code -lt 8) { break }\r\n"
        "  Start-Sleep -Milliseconds 400\r\n"
        "}\r\n"
        "Note ('robocopy ' + $code)\r\n"
        "if ($code -ge 8) { New-Item -ItemType File -Force -Path '" + quote (skip.getFullPathName()) + "' | Out-Null }\r\n"
        "Start-Process -FilePath '" + quote (home.getChildFile ("Studio 4000.exe").getFullPathName()) + "'\r\n"
        "Note 'relaunched'\r\n");

    if (! launchHelper (script))
        return finish (UpdateState::failed);

    // Leave busy set so a second check cannot arm another helper before this process exits.
    return UpdateState::staged;
}
}
