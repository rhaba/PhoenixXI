/**
 * Farplane UI - LuAshitacast profile files (see lacfiles.hpp).
 */
#include "lacfiles.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cwctype>
#include <fstream>
#include <iterator>
#include <sstream>
#include <system_error>

namespace farplaneui::lacfiles
{
    namespace
    {
        constexpr std::string_view kManifestHeader = "farplaneui-lac-backup 1";
        constexpr int kMaxSameStamp = 9; // backups in one second before giving up
        constexpr const char* kTempSuffix = ".fpui-tmp";

        auto ReadAll(const fs::path& p, std::string& out) -> bool
        {
            std::ifstream f(p, std::ios::binary);
            if (!f)
                return false;
            out.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
            return !f.bad();
        }
        auto WriteAll(const fs::path& p, std::string_view text) -> bool
        {
            std::ofstream f(p, std::ios::binary | std::ios::trunc);
            if (!f)
                return false;
            f.write(text.data(), static_cast<std::streamsize>(text.size()));
            f.close();
            return !f.fail();
        }
        // One manifest line: no line breaks inside a value.
        auto OneLine(std::string_view s) -> std::string
        {
            std::string out(s);
            for (char& c : out)
                if (c == '\r' || c == '\n')
                    c = ' ';
            return out;
        }
        auto SamePath(const fs::path& a, const fs::path& b) -> bool
        {
            std::wstring x = a.lexically_normal().wstring(), y = b.lexically_normal().wstring();
            const auto lower = [](std::wstring& s) {
                for (wchar_t& c : s)
                    c = static_cast<wchar_t>(std::towlower(c));
            };
            lower(x);
            lower(y);
            return x == y;
        }
        // A manifest name that stays inside the folder it is restored into.
        auto SafeRelative(const std::string& rel) -> bool
        {
            if (rel.empty())
                return false;
            const fs::path p(rel);
            if (p.is_absolute() || p.has_root_name() || p.has_root_directory())
                return false;
            for (const auto& part : p)
                if (part == "..")
                    return false;
            return true;
        }
        // Copies through a temporary file and one rename, so a reader never sees half a file.
        auto CopyInto(const fs::path& from, const fs::path& to, std::string& error) -> bool
        {
            std::string bytes;
            if (!ReadAll(from, bytes))
            {
                error = "can't read " + from.string();
                return false;
            }
            std::error_code ec;
            fs::create_directories(to.parent_path(), ec);
            fs::path temp = to;
            temp += kTempSuffix;
            if (!WriteAll(temp, bytes))
            {
                error = "can't write " + temp.string();
                fs::remove(temp, ec);
                return false;
            }
            fs::rename(temp, to, ec); // replaces an existing file (MoveFileExW with MOVEFILE_REPLACE_EXISTING)
            if (ec)
            {
                error = "can't replace " + to.string() + ": " + ec.message();
                fs::remove(temp, ec);
                return false;
            }
            return true;
        }
    } // namespace

    auto StampName(const Stamp& s) -> std::string
    {
        char buf[32]{};
        std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d_%02d%02d%02d", s.year, s.month, s.day, s.hour, s.minute, s.second);
        return buf;
    }

    auto BackupFolder(const fs::path& source, const fs::path& backupRoot, const Stamp& stamp, std::string_view reason) -> BackupResult
    {
        BackupResult r;
        std::error_code ec;
        if (!fs::is_directory(source, ec))
        {
            r.error = "no folder to back up at " + source.string();
            return r;
        }
        const std::string base = StampName(stamp);
        fs::path dest = backupRoot / base;
        for (int n = 2; fs::exists(dest, ec); ++n)
        {
            if (n > kMaxSameStamp)
            {
                r.error = "too many backups named " + base;
                return r;
            }
            dest = backupRoot / (base + "-" + std::to_string(n));
        }
        if (!fs::create_directories(dest, ec) || ec)
        {
            r.error = "can't create " + dest.string() + (ec ? ": " + ec.message() : "");
            return r;
        }
        const auto fail = [&](std::string why) {
            std::error_code ignored;
            fs::remove_all(dest, ignored); // no half backup left to be mistaken for a good one
            r.ok = false;
            r.files.clear();
            r.error = std::move(why);
            return r;
        };

        std::vector<std::string> files;
        for (fs::recursive_directory_iterator it(source, fs::directory_options::none, ec), end; !ec && it != end; it.increment(ec))
        {
            if (it->is_symlink(ec))
            {
                it.disable_recursion_pending();
                continue;
            }
            if (!it->is_regular_file(ec))
                continue;
            const fs::path rel = fs::relative(it->path(), source, ec);
            if (ec)
                return fail("can't name " + it->path().string() + ": " + ec.message());
            std::string copyError;
            if (!CopyInto(it->path(), dest / rel, copyError))
                return fail(copyError);
            std::string a, b;
            if (!ReadAll(it->path(), a) || !ReadAll(dest / rel, b) || a != b)
                return fail("the copy of " + it->path().string() + " doesn't match it");
            files.push_back(rel.generic_string());
        }
        if (ec)
            return fail("can't list " + source.string() + ": " + ec.message());
        std::sort(files.begin(), files.end());

        std::ostringstream m;
        m << kManifestHeader << "\n"
          << "source=" << OneLine(source.string()) << "\n"
          << "reason=" << OneLine(reason) << "\n"
          << "time=" << base << "\n";
        for (const auto& f : files)
            m << "file=" << f << "\n";
        if (!WriteAll(dest / kManifest, m.str()))
            return fail("can't write " + (dest / kManifest).string());
        r.ok     = true;
        r.folder = dest;
        r.files  = std::move(files);
        return r;
    }

    auto ReadManifest(const fs::path& backupFolder) -> BackupInfo
    {
        BackupInfo info;
        std::string text;
        if (!ReadAll(backupFolder / kManifest, text))
            return info;
        std::istringstream in(text);
        std::string line;
        if (!std::getline(in, line) || (!line.empty() && line.back() == '\r' ? line.substr(0, line.size() - 1) : line) != kManifestHeader)
            return info;
        while (std::getline(in, line))
        {
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            const size_t eq = line.find('=');
            if (eq == std::string::npos)
                continue;
            const std::string key = line.substr(0, eq), value = line.substr(eq + 1);
            if (key == "source")
                info.source = value;
            else if (key == "reason")
                info.reason = value;
            else if (key == "time")
                info.time = value;
            else if (key == "file" && SafeRelative(value))
                info.files.push_back(value);
        }
        info.folder = backupFolder;
        info.name   = backupFolder.filename().string();
        return info;
    }

    auto ListBackups(const fs::path& backupRoot) -> std::vector<BackupInfo>
    {
        std::vector<BackupInfo> out;
        std::error_code ec;
        if (!fs::is_directory(backupRoot, ec))
            return out;
        for (fs::directory_iterator it(backupRoot, ec), end; !ec && it != end; it.increment(ec))
        {
            if (!it->is_directory(ec))
                continue;
            BackupInfo info = ReadManifest(it->path());
            if (!info.folder.empty())
                out.push_back(std::move(info));
        }
        std::sort(out.begin(), out.end(), [](const BackupInfo& a, const BackupInfo& b) { return a.name > b.name; });
        return out;
    }

    void ReplaceGate::Warn(const fs::path& target)
    {
        step_   = Step::Warned;
        target_ = target;
        backup_.clear();
    }

    void ReplaceGate::Backed(const fs::path& target, const BackupResult& backup)
    {
        if (step_ != Step::Warned || !SamePath(target, target_) || !backup.ok)
        {
            Reset();
            return;
        }
        // The backup has to hold the file about to be replaced.
        const std::string name = target.filename().generic_string();
        const bool hasTarget =
            std::any_of(backup.files.begin(), backup.files.end(), [&](const std::string& f) { return SamePath(fs::path(f), fs::path(name)); });
        if (!hasTarget)
        {
            Reset();
            return;
        }
        step_   = Step::BackedUp;
        backup_ = backup.folder;
    }

    auto ReplaceGate::Confirm(const fs::path& target) -> bool
    {
        if (step_ != Step::BackedUp || !SamePath(target, target_))
        {
            Reset();
            return false;
        }
        step_ = Step::Open;
        return true;
    }

    void ReplaceGate::Reset(void)
    {
        step_ = Step::Idle;
        target_.clear();
        backup_.clear();
    }

    auto ReplaceGate::OpenFor(const fs::path& target) const -> bool { return step_ == Step::Open && SamePath(target, target_); }

    namespace
    {
        // `text` to `target` through a temporary file in the same folder, one rename, and a read back. The callers
        // decide whether an existing file may be replaced.
        auto WriteThrough(const fs::path& target, std::string_view text) -> Result
        {
            Result r;
            std::error_code ec;
            fs::create_directories(target.parent_path(), ec);
            fs::path temp = target;
            temp += kTempSuffix;
            if (!WriteAll(temp, text))
            {
                fs::remove(temp, ec);
                r.error = "can't write " + temp.string();
                return r;
            }
            fs::rename(temp, target, ec);
            if (ec)
            {
                fs::remove(temp, ec);
                r.error = "can't write " + target.string() + ": " + ec.message();
                return r;
            }
            std::string back;
            if (!ReadAll(target, back) || back != text)
            {
                r.error = target.string() + " doesn't read back as written";
                return r;
            }
            r.ok = true;
            return r;
        }
    } // namespace

    auto WriteProfile(const fs::path& target, std::string_view text, ReplaceGate* gate) -> Result
    {
        Result r;
        std::error_code ec;
        const bool exists = fs::exists(target, ec);
        if (exists && (gate == nullptr || !gate->OpenFor(target)))
        {
            r.error = target.string() + " exists: back it up and confirm before replacing it";
            return r;
        }
        if (gate != nullptr)
            gate->Reset(); // one write per confirmation
        return WriteThrough(target, text);
    }

    auto RestoreFiles(const BackupInfo& backup, const std::vector<std::string>& files, const fs::path& targetFolder) -> Result
    {
        Result r;
        if (backup.folder.empty())
        {
            r.error = "that backup has no readable backup.txt";
            return r;
        }
        const std::vector<std::string>& wanted = files.empty() ? backup.files : files;
        if (wanted.empty())
        {
            r.error = "that backup holds no files";
            return r;
        }
        for (const auto& rel : wanted)
        {
            const bool listed = std::find(backup.files.begin(), backup.files.end(), rel) != backup.files.end();
            if (!listed || !SafeRelative(rel))
            {
                r.error = rel + " isn't a file of that backup";
                return r;
            }
        }
        for (const auto& rel : wanted)
            if (!CopyInto(backup.folder / fs::path(rel), targetFolder / fs::path(rel), r.error))
                return r;
        r.ok = true;
        return r;
    }

    auto StarterProfile(std::string_view templateText, std::string_view job) -> std::string
    {
        if (templateText.find("local sets = {") == std::string_view::npos || job.empty())
            return {};
        std::string out(templateText);
        constexpr std::string_view kJob = "%JOB%";
        for (size_t at = out.find(kJob); at != std::string::npos; at = out.find(kJob, at + job.size()))
            out.replace(at, kJob.size(), job);
        return out;
    }

    namespace
    {
        // Where the flag's value starts in `text` ("false" or "true"), or npos: the first `local <flag> =` declaration.
        auto FlagValueAt(std::string_view text) -> size_t
        {
            for (size_t at = text.find(kInstructionsFlag); at != std::string_view::npos; at = text.find(kInstructionsFlag, at + 1))
            {
                size_t b = at;
                while (b > 0 && (text[b - 1] == ' ' || text[b - 1] == '\t'))
                    --b;
                if (b < 5 || text.substr(b - 5, 5) != "local" || (b > 5 && text[b - 6] != '\n' && text[b - 6] != '\r'))
                    continue; // a use, not the declaration at the start of a line
                size_t i = at + kInstructionsFlag.size();
                while (i < text.size() && (text[i] == ' ' || text[i] == '\t'))
                    ++i;
                if (i >= text.size() || text[i] != '=')
                    continue;
                ++i;
                while (i < text.size() && (text[i] == ' ' || text[i] == '\t'))
                    ++i;
                return i;
            }
            return std::string_view::npos;
        }
    } // namespace

    auto InstructionsRead(std::string_view text) -> int
    {
        const size_t at = FlagValueAt(text);
        if (at == std::string_view::npos)
            return -1;
        if (text.substr(at, 4) == "true")
            return 1;
        return text.substr(at, 5) == "false" ? 0 : -1;
    }

    auto SetInstructionsRead(std::string_view text) -> std::string
    {
        std::string out(text);
        const size_t at = FlagValueAt(text);
        if (at != std::string_view::npos && text.substr(at, 5) == "false")
            out.replace(at, 5, "true");
        return out;
    }

    auto CommonLoads(std::string_view text) -> std::vector<std::string>
    {
        std::vector<std::string> out;
        constexpr std::string_view kCall = "gFunc.LoadFile(";
        for (size_t at = text.find(kCall); at != std::string_view::npos; at = text.find(kCall, at + 1))
        {
            size_t i = at + kCall.size();
            if (i >= text.size() || (text[i] != '\'' && text[i] != '"'))
                continue;
            const char quote  = text[i++];
            const size_t end  = text.find(quote, i);
            if (end == std::string_view::npos)
                continue;
            std::string_view path = text.substr(i, end - i);
            for (const std::string_view prefix : {std::string_view("common\\\\"), std::string_view("common/")})
                if (path.substr(0, prefix.size()) == prefix)
                {
                    const std::string name(path.substr(prefix.size()));
                    if (!name.empty() && name.find_first_of("\\/") == std::string::npos && std::find(out.begin(), out.end(), name) == out.end())
                        out.push_back(name);
                }
        }
        return out;
    }

    auto IsRagProfile(std::string_view text) -> bool
    {
        const auto loads = CommonLoads(text);
        return std::find(loads.begin(), loads.end(), "gcmage.lua") != loads.end() || std::find(loads.begin(), loads.end(), "gcmelee.lua") != loads.end();
    }

    auto PlanCommon(const fs::path& bundledCommon, const fs::path& characterFolder, const fs::path& lacRoot) -> std::vector<CommonFile>
    {
        std::vector<CommonFile> plan;
        std::error_code ec;
        for (const auto& entry : fs::directory_iterator(bundledCommon, ec))
        {
            if (!entry.is_regular_file(ec) || entry.path().extension() != ".lua")
                continue;
            CommonFile f;
            f.name = entry.path().filename().string();
            std::string upstream;
            if (!ReadAll(entry.path(), upstream))
                return {};
            f.text     = SetInstructionsRead(upstream);
            f.upstream = upstream;
            const fs::path mine = characterFolder / "common" / f.name;
            std::string have;
            if (fs::exists(mine, ec))
            {
                if (!ReadAll(mine, have))
                    f.action = CommonAction::Kept;
                else if (have == f.text)
                    f.action = CommonAction::Same;
                else
                    f.action = have == upstream ? CommonAction::Write : CommonAction::Kept;
            }
            else if (fs::exists(lacRoot / "common" / f.name, ec))
                f.action = CommonAction::AtRoot;
            plan.push_back(std::move(f));
        }
        std::sort(plan.begin(), plan.end(), [](const CommonFile& a, const CommonFile& b) { return a.name < b.name; });
        return plan;
    }

    auto InstallCommon(const std::vector<CommonFile>& plan, const fs::path& characterFolder) -> Result
    {
        std::error_code ec;
        for (const auto& f : plan)
        {
            if (f.action != CommonAction::Write)
                continue;
            const fs::path target = characterFolder / "common" / f.name;
            // Replaced only while it is still exactly upstream's copy (PlanCommon's reason to replace it).
            std::string have;
            if (fs::exists(target, ec) && (!ReadAll(target, have) || have != f.upstream))
            {
                Result r;
                r.error = target.string() + " changed since it was checked; nothing more was written";
                return r;
            }
            const Result w = WriteThrough(target, f.text);
            if (!w.ok)
                return w;
        }
        Result r;
        r.ok = true;
        return r;
    }
} // namespace farplaneui::lacfiles
