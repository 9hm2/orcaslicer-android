// Import Configs of a preset bundle (.orca_printer / .orca_filament / .zip with bundle_structure.json).
//
// PresetBundle::import_presets files the presets of a bundle under user/<folder>/_local/<bundle id>/ and names them
// "_local/<bundle id>/<name>". A bundle exported without an "id" (the desktop's bundle_structure.json only has the
// older "bundle_id") gets a random id there, so every import of the same file made another copy of every preset
// instead of asking to overwrite. Here such an archive is copied with a stable id put into its bundle_structure.json.
//
// Selecting the imported printer then took the system process the printer inherits from, not the one of the bundle:
// bundle_print_for_printer picks the bundle's process to select with it.
#pragma once

#include <string>
#include <vector>
#include <boost/filesystem.hpp>
#include <nlohmann/json.hpp>

#include "libslic3r/PresetBundle.hpp"
#include "libslic3r/miniz_extension.hpp"

namespace orca { namespace bundle_import {

// what a bundle archive holds, read from its bundle_structure.json
struct Structure
{
    bool                     present{false};
    std::string              id;        // the stable id the presets are filed under
    std::string              printer;   // printer_preset_name (bare)
    std::vector<std::string> prints;    // bare names of process_config
};

// a bundle id is a single path component and part of preset names ("_local/<id>/<name>"): no '/' or '\'
inline std::string sanitize_id(const std::string &s)
{
    std::string out;
    for (unsigned char c : s)
        out += (c == '/' || c == '\\' || c == ':' || c < 0x20) ? '_' : char(c);
    while (!out.empty() && (out.front() == '.' || out.front() == ' ')) out.erase(out.begin());
    while (!out.empty() && out.back() == ' ') out.pop_back();
    return out;
}

inline std::string stem_of(const std::string &entry) { return boost::filesystem::path(entry).stem().string(); }

// The archive at `path`, or a copy of it in `tmp_dir` with a stable "id" in bundle_structure.json when it has none.
// Returns the path to import; `st` gets what the structure says.
inline std::string with_stable_id(const std::string &path, const std::string &tmp_dir, Structure &st)
{
    using json = nlohmann::json;
    mz_zip_archive in;
    mz_zip_zero_struct(&in);
    if (!Slic3r::open_zip_reader(&in, path)) return path;
    const int idx = mz_zip_reader_locate_file(&in, BUNDLE_STRUCTURE_JSON_NAME, nullptr, 0);
    size_t    size = 0;
    void     *data = idx < 0 ? nullptr : mz_zip_reader_extract_to_heap(&in, mz_uint(idx), &size, 0);
    json      j    = data ? json::parse(static_cast<const char *>(data), static_cast<const char *>(data) + size, nullptr, false) : json();
    if (data) mz_free(data);
    if (!j.is_object()) { Slic3r::close_zip_reader(&in); return path; }

    st.present = true;
    st.printer = j.value("printer_preset_name", "");
    if (j.contains("process_config") && j["process_config"].is_array())
        for (const auto &p : j["process_config"]) if (p.is_string()) st.prints.push_back(stem_of(p.get<std::string>()));
    st.id = j.contains("id") && j["id"].is_string() ? j["id"].get<std::string>() : std::string();
    if (!st.id.empty()) { Slic3r::close_zip_reader(&in); return path; }

    // the same printer / filament gives the same id, so importing it again asks to overwrite its presets
    const std::string type = j.value("bundle_type", "");
    std::string base = !st.printer.empty() ? "printer " + st.printer :
                       j.contains("filament_name") && j["filament_name"].is_string() ? "filament " + j["filament_name"].get<std::string>() :
                       j.value("bundle_id", "");
    st.id = sanitize_id("import " + base);
    if (st.id == "import ") { st.id.clear(); Slic3r::close_zip_reader(&in); return path; }
    j["id"] = st.id;
    const std::string patched = j.dump(1, '\t');

    boost::filesystem::create_directories(tmp_dir);
    const std::string out_path = (boost::filesystem::path(tmp_dir) / boost::filesystem::path(path).filename()).string();
    mz_zip_archive out;
    mz_zip_zero_struct(&out);
    bool ok = Slic3r::open_zip_writer(&out, out_path);
    for (mz_uint i = 0; ok && i < mz_zip_reader_get_num_files(&in); ++i)
        ok = int(i) == idx ? bool(mz_zip_writer_add_mem(&out, BUNDLE_STRUCTURE_JSON_NAME, patched.data(), patched.size(), MZ_DEFAULT_COMPRESSION))
                           : bool(mz_zip_writer_add_from_zip_reader(&out, &in, i));
    ok = ok && mz_zip_writer_finalize_archive(&out);
    Slic3r::close_zip_writer(&out);
    Slic3r::close_zip_reader(&in);
    if (!ok) { boost::system::error_code ec; boost::filesystem::remove(out_path, ec); st.id.clear(); return path; }
    return out_path;
}

inline std::string local_name(const std::string &id, const std::string &bare) { return std::string(PRESET_LOCAL_DIR) + "/" + id + "/" + bare; }

// what a user preset adds to the name of the preset it inherits from ("<parent> - fix" -> " - fix")
inline std::string name_suffix(const Slic3r::Preset &p)
{
    const std::string bare = Slic3r::get_preset_bare_name(p.name), parent = p.inherits();
    return !parent.empty() && bare.size() > parent.size() && bare.compare(0, parent.size(), parent) == 0 ? bare.substr(parent.size()) : std::string();
}

// the bundle's process to select with its printer (after the printer is selected, so compatibility is known): the one
// named like the printer ("<system process> - fix" with "<system printer> - fix"), else the first compatible one
inline std::string print_for_printer(Slic3r::PresetBundle &b, const Structure &st)
{
    const Slic3r::Preset *printer = b.printers.find_preset(local_name(st.id, st.printer), false);
    const std::string     suffix  = printer ? name_suffix(*printer) : std::string();
    std::string first;
    for (const std::string &bare : st.prints) {
        const Slic3r::Preset *p = b.prints.find_preset(local_name(st.id, bare), false);
        if (!p || !p->is_compatible) continue;
        if (!suffix.empty() && name_suffix(*p) == suffix) return p->name;
        if (first.empty()) first = p->name;
    }
    return first;
}

}} // namespace orca::bundle_import
