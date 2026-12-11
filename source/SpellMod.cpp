//=============================================================================
// Spellcross Mod Launcher
// ----------------------------------------------------------------------------
// Builder of game archives.
// 
// This code is part of Spellcross Mod Launcher project.
// (c) 2026, Stanislav Maslan, s.maslan@seznam.cz
// url: https://github.com/smaslan/Spellcross-Mod-Launcher
// Distributed under MIT license, https://opensource.org/licenses/MIT.
//=============================================================================
#include <regex>
#include <stdexcept>
#include <filesystem>
#include <sys/stat.h>
#include <vector>
#include <ranges>
#include <string>

#include "other.h"
#include "log.h"
#include "fs_archive.h"
#include "fsu_archive.h"
#include "spell_units.h"
#include "spell_randomizer.h"
#include "spell_font.h"
#include "spell_def.h"
#include "SpellLaunch.h"
#include "SimpleIni.h"
#include "cparse/shunting-yard.h"

#include "SpellMod.h"

// is path valid?
bool SpellModPath::isValid()
{
    return(!path.empty() || !alt_path.empty());
}


// make empty archive
SpellArchive::SpellArchive(std::string name,Type explicit_archive_type)
{
    m_name = name;
    m_fs = NULL;
    m_fsu = NULL;
    m_path = "";
    m_last_error = "";
    if(explicit_archive_type == Type::FS)
    {
        m_fs = new FSarchive(name);
    }
    else if(explicit_archive_type == Type::FSU)
    {
        m_fsu = new FSUarchive();
    }
}

// load data archive
SpellArchive::SpellArchive(SpellModPath &path,Type explicit_archive_type)
{
    m_name = "";
    m_fs = NULL;
    m_fsu = NULL;
    m_path = "";
    m_last_error = "";
    if(Load(path,explicit_archive_type))
        throw std::runtime_error(m_last_error);        
}

// clear archive data
void SpellArchive::Clear()
{
    if(m_fs)
        delete m_fs;
    m_fs = NULL;
    if(m_fsu)
        delete m_fsu;
    m_fsu = NULL;
}

SpellArchive::~SpellArchive()
{
    Clear();
}

// load archive from path (must be empty before)
int SpellArchive::Load(std::filesystem::path path, Type explicit_archive_type)
{
    m_last_error = "";
    
    if(!path.has_extension())
    {
        // source if folder: make archive from folder data:
        if(explicit_archive_type == Type::FSU)
        {        
            // FSU archive:
            if(m_fsu)
            {
                m_last_error = string_format("Creating FSU archive from directory \"%s\" to object SpellArchive failed! Object already has some archive loaded.",path);
                return(1);
            }
            m_fsu = new FSUarchive();
            if(m_fsu->LoadFolder(path))
            {
                m_last_error = m_fsu->m_last_error;
                delete m_fsu;
                m_fsu = NULL;
                return(1);
            }
            m_path = path;        
        }
        else
        {
            // FS archive:
            if(m_fs)
            {
                m_last_error = string_format("Creating FS archive from directory \"%s\" to object SpellArchive failed! Object already has some archive loaded.",path);
                return(1);
            }
            m_fs = new FSarchive();
            if(m_fs->LoadFolder(path))
            {
                m_last_error = m_fs->m_last_error;
                delete m_fs;
                m_fs = NULL;
                return(1);
            }
            m_path = path;
        }

    }    
    else if(iequals(path.extension().string(),".FS"))
    {
        // try load FS archive data
        if(m_fsu)
        {
            m_last_error = string_format("Loading FS archive \"%s\" to object SpellArchive failed! Object already has some archive loaded.",path);
            return(1);
        }
        try{
            m_fs = new FSarchive(path);
            m_path = path;
        }
        catch(const std::runtime_error& error) {
            m_last_error = string_format("Loading FS archive failed (%s)!",error.what());
            return(1);
        }
    }
    else if(iequals(path.extension().string(),".FSU"))
    {
        // try load FSU archive data
        if(m_fsu)
        {
            m_last_error = string_format("Loading FSU archive \"%s\" to object SpellArchive failed! Object already has some archive loaded.",path);
            return(1);
        }
        try {
            m_fsu = new FSUarchive(path.wstring(), FSUarchive::Options::NO_DECODE);
            m_path = path;
        }catch(const std::runtime_error& error) {
            m_last_error = string_format("Loading FSU archive (%s) failed (%s)!",path,error.what());
            return(1);
        }
    }
    return(0);
}

// load archive from path (must be empty before)
int SpellArchive::Load(SpellModPath& path,Type explicit_archive_type)
{
    m_last_error = "";
    
    std::vector<std::filesystem::path> path_list = {path.path, path.alt_path};
    for(auto& path: path_list)
    {
        if(path.empty())
            return(1);
        if(!Load(path,explicit_archive_type))
            return(0);
    }
    return(1);
}

// save archive to path
int SpellArchive::Save(std::filesystem::path path,bool allow_overwrite)
{
    m_last_error = "";
    if(m_fs)
    {
        // FS archive
        auto err = m_fs->SaveFile(path,allow_overwrite);
        m_last_error = m_fs->m_last_error;
        return(err);
    }
    else if(m_fsu)
    {
        // FSU archive
        auto err = m_fsu->Save(path,allow_overwrite);
        m_last_error = m_fsu->m_last_error;
        return(err);
    }
    else
        return(1);
}

// get last error string
std::string SpellArchive::GetLastError()
{
    return(m_last_error);
}

// is archive folder?
bool SpellArchive::isFolder()
{
    return(!m_path.has_extension());
}

// is archive empty?
bool SpellArchive::isEmpty()
{
    if(!m_fs && !m_fsu)
        return(true);
    if(m_fs && !m_fs->Count())
        return(true);
    if(m_fsu && !m_fsu->GetCount())
        return(true);
    return(false);
}

// get items count
int SpellArchive::Count()
{
    if(!m_fs && !m_fsu)
        return(0);
    if(m_fs)
        return(m_fs->Count());
    if(m_fsu)
        return(m_fsu->GetCount());
    return(0);
}

// get items count as string
std::string SpellArchive::CountStr()
{
    if(!m_fs && !m_fsu)
        return("0");
    if(m_fs)
        return(string_format("%d",m_fs->Count()));
    if(m_fsu)
        return(string_format("%d/%d",m_fsu->GetCount(),m_fsu->GetCountFiles()));
    return("0");
}

// get list of items in archive
std::vector<std::string> SpellArchive::GetItemNames()
{
    if(m_fs)
        return(m_fs->GetFileNames());
    else if(m_fsu)
        return(m_fsu->GetResourceNames());
    std::vector<std::string> list;
    return(list);
}

// try get file from archive
int SpellArchive::GetFile(std::string name,std::vector<uint8_t>& data)
{
    m_last_error = "";

    data.clear();
    if(m_fs)
    {
        auto err = m_fs->GetFile(name.c_str(), data);
        m_last_error = m_fs->m_last_error;
        return(err);
    }
    else if(m_fsu)
    {
        m_last_error = "GetFile from FSU archive not implemented!";
        return(1);
    }
    m_last_error = string_format("Get file \"%s\" from spell archive failed! No archive loaded yet.",name.c_str());
    return(1);
}
// try get file from archive
int SpellArchive::GetFile(std::string name,std::string& data)
{
    std::vector<uint8_t> bin;
    if(GetFile(name,bin))
        return(1);    
    data = std::string(bin.begin(), bin.end());
    return(0);
}

// try get file from archive
bool SpellArchive::ExistFile(std::string name)
{
    if(m_fs)
    {
        return(!m_fs->GetFileRec(name.c_str()) != NULL);
    }
    else if(m_fsu)
    {
        return(m_fsu->GetResource(name.c_str()) != NULL);
    }
    return(false);
}

// try get file from archive
/*std::vector<uint8_t> *SpellArchive::GetFile(std::string& name)
{
    m_last_error = "";
    if(!m_fs)
        return(NULL);
    return(m_fs->GetFileData(name.c_str()));
}*/

// remove file from archive (no error if not found)
int SpellArchive::RemoveFile(std::string& name,bool ignore_error)
{
    m_last_error = "";

    if(!m_fs && !m_fsu && !ignore_error)
    {
        m_last_error = string_format("Cannot remove file \"%s\" from archive! Empty archive.",name);
        return(1);
    }

    if(m_fs)
    {
        // FS archive:
        int err = m_fs->RemoveFile(name);
        if(err && !ignore_error)
        {
            m_last_error = m_fs->m_last_error;
            return(1);
        }
    }
    else if(m_fsu)
    {
        // FSU archive:
        if(m_fsu->RemoveResource(name,ignore_error))
        {
            m_last_error = string_format("Cannot remove resource \"%s\" from FSU archive! Resource not found.",name);
            return(1);
        }        
    }
    return(0);
}

// add file from another archive
int SpellArchive::AddFile(SpellArchive &src, std::string name, bool allow_replace, std::string new_name)
{   
    m_last_error = "";

    if(src.m_fs && !m_fs)
    {
        // first file to add: make blank FS
        m_fs = new FSarchive();
    }
    if(src.m_fsu && !m_fsu)
    {
        // first file to add: make blank FSU
        m_fsu = new FSUarchive();
    }

    if(m_fs)
    {    
        // FS archive:
        if(!src.m_fs)
        {
            m_last_error = string_format("Cannot add FSU data to FS archive!");
            return(1);
        }
        auto data = src.m_fs->GetFileData(name.c_str());
        if(!data)
        {
            m_last_error = string_format("Adding file \"%s\" to FS archive failed! File not found in source archive \"%s\".",name,src.m_fs->m_file_path);
            return(1);
        }
        // optional rename
        if(!new_name.empty())
            name = new_name;
        auto err = m_fs->AddFile(name,*data,allow_replace);
        m_last_error = m_fs->m_last_error;
        return(err);
    }
    if(m_fsu)
    {
        // FSU archive:
        if(!src.m_fsu)
        {
            m_last_error = string_format("Cannot add FS data to FSU archive!");
            return(1);
        }
        auto data = src.m_fsu->GetResource(name.c_str());        
        if(!data)
        {
            m_last_error = string_format("Adding file \"%s\" to FSU archive failed! File not found in source archive.",name);
            return(1);
        }        
        auto err = m_fsu->AddResource(data,allow_replace,new_name);
        m_last_error = m_fsu->m_last_error;
        return(err);
    }
    return(1);
}

// add file data from raw string
int SpellArchive::AddFile(std::string &string,std::string name,bool allow_replace)
{
    m_last_error = "";

    if(m_fsu)
    {
        m_last_error = string_format("Cannot add raw text to FSU archive!");
        return(1);
    }
    if(!m_fs)
    {
        // first file to add: make blank FS
        m_fs = new FSarchive();
    }
    if(m_fs)
    {
        // FS archive:
        std::vector<uint8_t> data(string.begin(), string.end());
        auto err = m_fs->AddFile(name,data,allow_replace);
        m_last_error = m_fs->m_last_error;
        return(err);
    }
    if(m_fsu)
    {
        // FSU archive:        
    }
    return(1);
}

// add file data from raw vector
int SpellArchive::AddFile(std::vector<uint8_t>& data,std::string name,bool allow_replace)
{
    m_last_error = "";

    if(m_fsu)
    {
        m_last_error = string_format("Cannot add raw data to FSU archive!");
        return(1);
    }
    if(!m_fs)
    {
        // first file to add: make blank FS
        m_fs = new FSarchive();
    }
    if(m_fs)
    {
        // FS archive:
        auto err = m_fs->AddFile(name,data,allow_replace);
        m_last_error = m_fs->m_last_error;
        return(err);
    }
    if(m_fsu)
    {
        // FSU archive:        
    }
    return(1);
}

// compare two archive by content
bool SpellArchive::Compare(SpellArchive& ref)
{
    if(m_fs)
    {
        if(!ref.m_fs)
            return(false);
        return(m_fs->CompareArchives(ref.m_fs));
    }
    else if(m_fsu)
    {
        if(!ref.m_fsu)
            return(false);
        return(m_fsu->Compare(ref.m_fsu));
    }
    else
        return(false);
}


SpellMod::SpellMod()
{    
    m_stdout_cb = NULL;    
    Clear();
};

SpellMod::~SpellMod()
{
    for(auto &item: m_sources)
        delete item;
    m_sources.clear();
    m_paths.clear();
    m_def.clear();
};

// set console output function
void SpellMod::SetConsoleOutCb(std::function<void(std::string)> status_cb)
{
    m_stdout_cb = status_cb;
}

// write stuff to console
template<typename... Args> void SpellMod::PrintConsole(const std::string fmt, Args... args)
{
    if(m_stdout_cb)
        m_stdout_cb(string_format(fmt,args...));
}
template<typename... Args> void SpellMod::PrintConsoleWithLog(const std::string fmt,Args... args)
{
    LogFile::Write(fmt,args...);
    if(m_stdout_cb)
        m_stdout_cb(string_format(fmt,args...));
}

// get DEF section
int SpellMod::GetClass(std::string def, std::string class_name,SpellModCmdList &commands)
{
    commands.clear();

    auto lines = get_text_lines(def);
    int start_line = -1;
    int end_line = -1;
    for(int cmd_line = 0; cmd_line < lines.size(); cmd_line++)
    {
        auto tokens = regexp_get(lines[cmd_line], "^\\s*(class\\s+" + class_name + ")\\s*\\{?");
        if(tokens.empty())
            continue;
        start_line = cmd_line + 1;
        break;
    }
    if(start_line < 0)
        return(1);
    for(int cmd_line = start_line; cmd_line < lines.size(); cmd_line++)
    {
        auto tokens = regexp_get(lines[cmd_line],"\\s*^(?!//)(\\})");
        if(tokens.empty())
            continue;
        end_line = cmd_line;
        break;
    }
    if(end_line < 0)
        return(1);

    // extract class section
    /*std::regex secexp("([\\s\\S]*?^\\s*class\\s+" + class_name + "[\\s\\S]*?\\{)([\\s\\S]*?)^\\s*?\\}");
    std::smatch match;
    std::regex_search(def,match,secexp);
    if(match.size() != 3)
        return(1);

    // count lines before class section
    auto prefix = match[1].str();
    int cmd_line = std::count(prefix.begin(), prefix.end(), '\n');

    // parse class content
    auto lines = get_text_lines(match[2]);*/

    for(int cmd_line = start_line; cmd_line < end_line; cmd_line++)
    {
        
        /*auto cmd = regexp_get(lines[cmd_line],"\\s*^(?!//)(.*?(?=\\/\\/|$))");
        if(cmd.empty())
            continue;
        cmd = regexp_get(cmd[0], "(.*);");
        if(cmd.empty())
            continue;*/

        // try extract command portion of line
        auto line = lines[cmd_line];
        bool is_string = false;
        auto pend = line.begin();
        for(auto p = line.begin(); p < line.end(); p++)
        {
            if(*p == '\"')
            {
                // string section
                is_string = !is_string;
                continue;
            }
            
            // potential end of command mark
            if(!is_string && *p == ';')
                pend = p;

            if(!is_string && (p + 1) < line.end() && p[0] == '/' && p[1] == '/')
            {
                // comment
                break;
            }
        }
        line = line.substr(0,pend - line.begin());
        if(line.empty())
            continue;

        commands.emplace_back();
        commands.back().m_cmd = line;
        commands.back().m_raw = lines[cmd_line];
        commands.back().m_line = cmd_line + 1;
    }
    
    return(0);
}

// check if command is asignement "left=right", return left, right
int SpellModCmd::isAssign(std::string& left,std::string& right)
{
    /*auto tokens = regexp_get(m_cmd,"(.+?)\\((.*?)\\)");
    if(!tokens.empty())
        return(0);
    left.clear();
    right.clear();
    tokens = regexp_get(m_cmd,"(.+?)\s*=\s*?(.*)");
    if(tokens.size() != 2)
        return(0);
    left = tokens[0];
    right = tokens[1];*/

    std::vector<std::string> func_params;
    std::string rest;
    auto is_func = isFunction(left,func_params,rest);
    if(is_func)
        return(0);
    if(func_params.size() != 1)
        return(0);
    right = func_params[0];
    return(1);
}

// check if command is function, separete name an parameters list
int SpellModCmd::isFunction(std::string& func_name,std::vector<std::string>& func_params,std::string& rest)
{
    func_params.clear();
    func_name.clear();
    rest.clear();
    
    std::string par;
    std::string::iterator par_start;
    std::string::iterator qu_end;
    bool is_func = false;
    bool is_string = false;
    bool was_quote = false;
    for(auto p = m_cmd.begin(); p < m_cmd.end(); p++)
    {
        if(*p == '\"')
        {
            // string section
            is_string = !is_string;
            if(is_string)
            {                
                par = trim_whites(m_cmd.substr(par_start - m_cmd.begin(),p - par_start));
                if(par.empty())
                {
                    par_start = p + 1;
                    was_quote = true;
                }
            }
            else
            {
                if(was_quote)
                    par = m_cmd.substr(par_start - m_cmd.begin(),p - par_start);
                qu_end = p + 1;
            }
            continue;
        }
        if(is_string)
            continue;
        
        if(!is_func && *p == '=')
        {
            func_name = trim_whites(m_cmd.substr(0,p - m_cmd.begin()));
            par = trim_whites(m_cmd.substr(p - m_cmd.begin() + 1));
            auto toks = regexp_get(par,"^\"(.*)\"$");
            if(!toks.empty())
                par = toks[0];
            func_params.push_back(par);
            break;
        }
        if(*p == '(')
        {
            func_name = m_cmd.substr(0,p - m_cmd.begin());
            par_start = p + 1;
            is_func = true;
            continue;
        }
        if(*p == ')' || *p == ',')
        {
            if(!was_quote)
                par = trim_whites(m_cmd.substr(par_start - m_cmd.begin(),p - par_start));
            else
            {
                // append rest of parameter range if it is not empty, e.g. (...,{"quoted string";some extra stuff},...)
                auto rest = m_cmd.substr(qu_end - m_cmd.begin(),p - qu_end);
                if(!trim_whites(rest).empty())
                    par += rest;
            }
            if(*p != ')' || !par.empty())
                func_params.push_back(par);
            par.clear();
            par_start = p + 1;            
            was_quote = false;
        }
        if(is_func && *p == ')')
        {
            rest = trim_whites(m_cmd.substr(p - m_cmd.begin() + 1));
            break;
        }
    }

    /*auto tokens = regexp_get(m_cmd,"(.+?)\\((.*?)\\)");
    if(tokens.size() != 2)
        return(0);
    func_name = tokens[0];
    func_params = get_text_lines(tokens[1],true,',');*/

    return(is_func);
}


// clead mod record
void SpellMod::Clear()
{
    m_paths.clear();
    for(auto &item: m_sources)   
        delete item;
    m_sources.clear();
    m_options.clear();
}

// try to get path variable or null
SpellModPath *SpellMod::GetPath(std::string name)
{
    for(auto &path: m_paths)
        if(path.name == name)
            return(&path);
    return(NULL);
}

// build/parse path (expand variables)
SpellModPath SpellMod::ParsePath(std::filesystem::path path,std::filesystem::path alt_path,std::string name)
{
    SpellModPath new_path;
    new_path.name = name;

    // try replace variables
    auto path_str = path.string();
    auto alt_path_str = path_str;
    bool has_alt_path = false;
    while(true)
    {
        auto var = regexp_get(path_str,"%(.+?)%");
        if(var.empty())
            break;
        auto subst = GetPath(var[0]);
        if(!subst)
            return(new_path);
        path_str = strrep(path_str,"%"+var[0]+"%",subst->path.string());
        if(!subst->alt_path.empty())
        {
            alt_path_str = strrep(alt_path_str,"%"+var[0]+"%",subst->alt_path.string());
            has_alt_path = true;
        }
    }

    if(has_alt_path && !alt_path.empty())
        return(new_path); // alt path double defined
    if(has_alt_path)
        alt_path = alt_path_str;

    // make new path
    new_path.path = std::filesystem::path(path_str).lexically_normal();
    if(!alt_path.empty())
        new_path.alt_path = std::filesystem::path(alt_path).lexically_normal();
    return(new_path);
}

// add path, returns pointer or null if duplicate exists or error
SpellModPath* SpellMod::AddPath(std::string name,std::filesystem::path path,std::filesystem::path alt_path,bool overwrite)
{
    m_last_error.clear();

    // check duplicates
    auto cur_path = GetPath(name);
    if(cur_path && !overwrite)
    {
        m_last_error = string_format("Cannot define path variable \"%s\". It already exist.",name);
        return(NULL);
    }

    std::string var_value;
    if(!GetVar(name,var_value))
    {
        m_last_error = string_format("Cannot define path variable \"%s\". It already exist as local variable.",name);
        return(NULL);
    }

    auto new_path = ParsePath(path, alt_path, name);
    if(!new_path.isValid())
        return(NULL);
    if(cur_path)
    {
        // exists - just modify
        *cur_path = new_path;
        return(cur_path);
    }
    // add new
    m_paths.push_back(new_path);
    return(&m_paths.back());
}

// clear local variable
void SpellMod::ClearVars()
{
    m_vars.clear();    

    // add default variables
    AddVar("YYYYMMDD",get_date_str_yyyymmdd(),true);
    AddVar("DATE",get_local_time_str(),true);
    AddVar("VER",(m_ver.engine_ver == SpellLaunch::EngineVersion::ENG)?"\"ENG\"":"\"CZE\"",true);
}

// try get variable
int SpellMod::GetVar(std::string name,std::string& value)
{
    for(auto it = m_vars.begin(); it != m_vars.end(); it++)
    {
        if(it->first != name)
            continue;
        value = it->second;
        return(0);
    }
    return(1);
}

// try add variable to list
int SpellMod::AddVar(std::string name,std::string value,bool allow_update)
{    
    m_last_error.clear();
    auto path = GetPath(name);
    if(path)
    {
        m_last_error = string_format("Cannot define variable \"%s\". It exist as path variable.",name);
        return(1);
    }
    if(GetOption(name))
    {
        m_last_error = string_format("Cannot define variable \"%s\". It exist as option variable.",name);
        return(1);
    }
    for(auto it = m_vars.begin(); it != m_vars.end(); it++)
    {
        if(it->first != name)
            continue;
        if(!allow_update)
        {
            m_last_error = string_format("Cannot define variable \"%s\". It already exists.",name);
            return(1);
        }
        it->second = value;
        return(0);
    }    
    m_vars.insert({name,value});
    return(0);
}

// replace variable(s) in string
void SpellMod::ReplaceVars(std::string &string)
{
    for(auto it = m_vars.begin(); it != m_vars.end(); it++)
    {
        auto key = string_format("%%%s%%",it->first);
        string = strrep(string,key,it->second);
    }
}

// get source archive from memory (or null if not loaded)
SpellArchive* SpellMod::GetArchive(SpellModPath &path)
{
    for(auto &item: m_sources)
        if(!item->m_path.empty() && item->m_path == path.path)
            return(item);
    for(auto& item: m_sources)
        if(!item->m_path.empty() && item->m_path == path.alt_path)
            return(item);
    return(NULL);
}

// get source archive from memory by name (or null if not loaded)
SpellArchive* SpellMod::GetArchiveByName(std::string name)
{
    for(auto& item: m_sources)
        if(!item->m_name.empty() && item->m_name == name)
            return(item);
    return(NULL);
}

// load source archive to memory or return pointer to already loaded
SpellArchive* SpellMod::LoadArchive(SpellModPath &path, SpellArchive::Type arch_type)
{
    m_last_error = "";

    SpellArchive *arch = GetArchive(path);
    if(arch)
        return(arch);

    // try load archive data
    try {
        arch = new SpellArchive(path,arch_type);
    }catch(const std::runtime_error& error) {
        m_last_error = string_format("%s",error.what());
        return(NULL);
    }

    // add to list
    m_sources.push_back(arch);
    
    return(arch);
}

// make blank archive with target path
SpellArchive* SpellMod::MakeArchive(std::string name, SpellArchive::Type arch_type)
{
    m_last_error = "";

    // check duplicates
    SpellArchive* arch = GetArchiveByName(name);
    if(arch)
    {
        m_last_error = string_format("Archive %s already exist!",name);
        return(NULL);
    }

    // try create archive    
    try{
        arch = new SpellArchive(name,arch_type);
    }catch(const std::runtime_error& error) {
        m_last_error = string_format("%s",error.what());
        return(NULL);
    }

    // add to list
    m_sources.push_back(arch);

    return(arch);
}


// try get mod option
SpellModOption *SpellMod::GetOption(std::string label)
{
    for(auto &opt: m_options)
        if(opt.label == label)
            return(&opt);
    return(NULL);
}

// add mod options record
SpellModOption *SpellMod::AddOption(std::string label,std::string description,int min,int max,int def,std::vector<std::string> &enum_strings)
{
    if(GetOption(label))
    {
        // already exist
        m_last_error = string_format("Option with label \"%s\" already exists!",label);
        return(NULL);
    }

    // add option
    SpellModOption opt;
    opt.label = label;
    opt.description = description;
    opt.min_value = min;
    opt.max_value = max;
    opt.def_value = def;
    opt.value = opt.def_value;
    opt.enum_list = enum_strings;
    m_options.push_back(opt);

    return(&m_options.back());
}

// is mod option enum type?
bool SpellModOption::isEnum()
{
    return(!enum_list.empty());
}

// get map of options
std::map<int,std::string> SpellModOption::GetEnumMap()
{
    std::map<int,std::string> list;
    int val = min_value;
    for(auto &item: enum_list)
        list.insert({val++,item});
    return(list);
}

// get enym string value of option
std::string SpellModOption::GetEnumValue()
{
    if(value < min_value || value > max_value || (value - min_value) >= enum_list.size())
        return(string_format("<%d>",value));
    return(enum_list[value - min_value]);
}


// basic parse of mod DEF file
int SpellMod::LoadDEF(Config& config)
{
    LogFile::Write("SpellMod::LoadDEF():\n");
    LogFile::SetIndent(+1);

    auto mod_dir = config.mod_path.parent_path();
    m_ver = config.ver;

    // define basic paths if not done yet
    LogFile::Write(" - defining basic paths\n");
    AddPath("SPELL",config.spell_dir);
    if(!config.spellcd_dir.empty())
        AddPath("SPELLCD",config.spellcd_dir);
    AddPath("SPELLANY",config.spell_dir,config.spellcd_dir);

    // load DEF file
    PrintConsoleWithLog(" - Loading mod DEF file (%s) ... ",config.mod_path);
    if(loadstr(config.mod_path,m_def))
    {
        PrintConsoleWithLog("failed!\n");
        LogFile::SetIndent(-1);
        return(1);
    }
    PrintConsoleWithLog("done.\n");
    // normalize line breaks
    m_def = strrep(m_def,"\r\n","\n");

    // parse PATH section
    PrintConsoleWithLog(" - Parsing PATH section ... ");
    SpellModCmdList cmd_list;
    if(GetClass(m_def,"PATH",cmd_list))
    {
        PrintConsoleWithLog("failed! Missing PATH section.\n");
        LogFile::SetIndent(-1);
        return(1);
    }
    for(auto& cmd: cmd_list)
    {
        std::string var_name;
        std::string var_value;
        std::string func_name;
        std::string func_rest;
        std::vector<std::string> func_params;
        if(cmd.isAssign(var_name,var_value))
        {
            // likely path assign
            auto path = std::filesystem::path(var_value).lexically_normal();
            auto p_path = ParsePath(path);
            if(!p_path.isValid())
            {
                PrintConsoleWithLog("failed! Line %d: adding path \"%s\".\n",cmd.m_line,cmd.m_raw);
                LogFile::SetIndent(-1);
                return(1);
            }            
            if(std::filesystem::path(p_path.path).is_relative())
                path = mod_dir / path;
            if(!AddPath(var_name,path,"",true))
            {
                PrintConsoleWithLog("failed! Line %d: adding path \"%s\".\n",cmd.m_line,cmd.m_raw);
                LogFile::SetIndent(-1);
                return(1);
            }
        }
        else if(cmd.isFunction(func_name,func_params,func_rest))
        {
            // functions
            if(func_name == "version")
            {
                // lock mod to certain game version:
                //   version(version_name); // where version name is CZE or ENG
                if(func_params.size() != 1)
                {
                    PrintConsoleWithLog("failed! Line %d: wrong params count in command \"%s\".\n",cmd.m_line,cmd.m_raw);
                    LogFile::SetIndent(-1);
                    return(1);
                }
                SpellLaunch::EngineVersion target_ver = SpellLaunch::EngineVersion::NONE;
                auto ver_str = toupper(func_params[0]);
                if(ver_str == "EN" || ver_str == "ENG")
                    target_ver = SpellLaunch::EngineVersion::ENG;
                else if(ver_str == "CZ" || ver_str == "CZE")
                    target_ver = SpellLaunch::EngineVersion::CZE;
                else
                {
                    PrintConsoleWithLog("failed! Line %d: wrong value of version name in command \"%s\". Must be CZE or ENG\n",cmd.m_line,cmd.m_raw);
                    LogFile::SetIndent(-1);
                    return(1);
                }
                if(config.ver.engine_ver != target_ver)
                {
                    PrintConsoleWithLog("failed! Line %d: requested game version %s not matching selected game enegine version in command \"%s\". \n",cmd.m_line,ver_str,cmd.m_raw);
                    LogFile::SetIndent(-1);
                    return(1);
                }                
            }
            if(func_name == "exeversion")
            {
                // lock mod to certain game version:
                //   exeversion(exe_version_name(s));
                if(func_params.size() < 1)
                {
                    PrintConsoleWithLog("failed! Line %d: wrong params count in command \"%s\".\n",cmd.m_line,cmd.m_raw);
                    LogFile::SetIndent(-1);
                    return(1);
                }                               

                // check version(s)
                auto vid = iequals(func_params,config.ver.version_name);
                if(vid < 0)
                {
                    PrintConsoleWithLog("failed! Line %d: EXE version \"%s\" not supported by this mod!\n"
                        "Only version(s) {%s} supported.\n"
                        "Either select different game (EXE) version or try using 'Setup->Apply patch to SPELCROS.EXE'.\n"
                        "Also you may have old version of Spellcross Mod Launcher. Maybe try update?\n",
                        cmd.m_line,config.ver.version_name,merge_text_lines(func_params,",",true));
                    LogFile::SetIndent(-1);
                    return(1);
                }
            }
            if(func_name == "minexeversion")
            {
                // lock mod to minimum version number:
                //   minexeversion(min_exe_version_name);
                if(func_params.size() != 1)
                {
                    PrintConsoleWithLog("failed! Line %d: wrong params count in command \"%s\".\n",cmd.m_line,cmd.m_raw);
                    LogFile::SetIndent(-1);
                    return(1);
                }

                // identify min version
                auto min_ver_name = func_params[0];
                SpellLaunch::GameVersion min_ver;
                if(SpellLaunch::GetVer(min_ver_name,min_ver))
                {
                    PrintConsoleWithLog("failed! Line %d: wrong param value in command \"%s\". Version name \"%s\" not recognized in current version of Spellcross Mod Launcher. "
                        "It may be typo in mod DEF file or maybe try update Launcher to new version.\n",cmd.m_line,cmd.m_raw,min_ver_name);
                    LogFile::SetIndent(-1);
                    return(1);
                }

                // check version
                if(config.ver.exe_version < min_ver.exe_version)
                {
                    PrintConsoleWithLog("failed! Line %d: EXE version \"%s\" not supported by this mod!\n"
                        "Only version \"%s\" or higher supported.\n"
                        "Either select different game (EXE) version or try using 'Setup->Apply patch to SPELCROS.EXE'.\n"
                        "Also you may have old version of Spellcross Mod Launcher. Maybe try update?\n",
                        cmd.m_line,config.ver.version_name,min_ver_name);
                    LogFile::SetIndent(-1);
                    return(1);
                }
            }
            else if(func_name == "option")
            {
                // mod option definition
                if(func_params.size() < 5)
                {
                    PrintConsoleWithLog("failed! Line %d: not enough parameters for command \"%s\".\n",cmd.m_line,cmd.m_raw);
                    LogFile::SetIndent(-1);
                    return(1);
                }
                auto opt_label = func_params[0];
                int opt_min,opt_max,opt_default;
                if(str2int(func_params[2],opt_min))
                {
                    PrintConsoleWithLog("failed! Line %d: wrong value of parameter 3 (min value) for command \"%s\".\n",cmd.m_line,cmd.m_raw);
                    LogFile::SetIndent(-1);
                    return(1);
                }
                if(str2int(func_params[3],opt_max) || opt_max < opt_min)
                {
                    PrintConsoleWithLog("failed! Line %d: wrong value of paramter 4 (max value) for command \"%s\".\n",cmd.m_line,cmd.m_raw);
                    LogFile::SetIndent(-1);
                    return(1);
                }
                if(str2int(func_params[4],opt_default) || opt_default < opt_min || opt_default > opt_max)
                {
                    PrintConsoleWithLog("failed! Line %d: wrong value of paramter 5 (default value) for command \"%s\".\n",cmd.m_line,cmd.m_raw);
                    LogFile::SetIndent(-1);
                    return(1);
                }
                std::vector<std::string> opt_enums;
                if(func_params.size() >= 6)
                {
                    auto enum_str = regexp_get(func_params[5],"\\{(.*)\\}$");
                    if(!enum_str.empty())
                        opt_enums = str_split(enum_str[0],';',true);
                    if(!enum_str.empty() && opt_enums.size() != opt_max - opt_min + 1)
                    {
                        PrintConsoleWithLog("failed! Line %d: wrong count of option strings in paramter 6 for command \"%s\".\n",cmd.m_line,cmd.m_raw);
                        LogFile::SetIndent(-1);
                        return(1);
                    }
                }
                auto option = AddOption(opt_label,func_params[1],opt_min,opt_max,opt_default,opt_enums);
                if(!option)
                {
                    PrintConsoleWithLog("failed! Line %d: failed addition mod option by command \"%s\".\n",cmd.m_line,cmd.m_raw);
                    LogFile::SetIndent(-1);
                    return(1);
                }

                // try assign option value if exist
                for(auto &opt: config.options)
                    if(opt.label == opt_label)
                    {
                        if(opt.value < opt_min || opt.value > opt_max)
                        {
                            PrintConsoleWithLog("failed! Line %d: provided option value %d outside defined range %d to %d for command \"%s\".\n",cmd.m_line,opt.value,opt_min,opt_max,cmd.m_raw);
                            LogFile::SetIndent(-1);
                            return(1);
                        }
                        option->value = opt.value;
                    }
            }
        }
        else
        {
            PrintConsoleWithLog("failed! Line %d: uknown command \"%s\". Either wrong data in mod DEF file or you may have old version of Spellcross Mod Launcher. Maybe try update?\n",cmd.m_line,cmd.m_raw);
            LogFile::SetIndent(-1);
            return(1);
        }
    }
    PrintConsoleWithLog("done\n");
    

    // check MAKE folder
    LogFile::Write("- checking MAKE folder ... ");
    auto path = GetPath("MAKE");
    if(!path->isValid())
    {
        // missing MAKE folder definition
        PrintConsoleWithLog("failed! Missing MAKE variable defintion.");
        LogFile::SetIndent(-1);
        return(1);
    }
    auto make_dir = path->path;
    LogFile::Write("done.\n");

    // make sure MAKE folder exist
    LogFile::Write("- creating MAKE folder ... ");
    std::filesystem::create_directories(make_dir);
    LogFile::Write("done\n");
    LogFile::SetIndent(-1);

    return(0);
}

// try parse expression for conditional commands
int SpellMod::ParseExpression(std::string expr,bool &result)
{
    m_last_error = "";
    result = false;

    // replace %option% by _option_ and build expression parser variables list
    cparse::TokenMap vars;    
    for(auto &opt: m_options)
    {
        auto opt_name = string_format("%%%s%%",opt.label);
        auto var_name = string_format("_%s_",opt.label);
        vars[var_name] = opt.value;
        expr = strrep(expr,opt_name,var_name);
    }
    // the same for variables
    for(auto &var: m_vars)
    {
        auto opt_name = string_format("%%%s%%",var.first);
        auto var_name = string_format("_%s_",var.first);
        vars[var_name] = var.second;
        expr = strrep(expr,opt_name,var_name);
    }    
    /*vars["_VER_"] = (m_ver == SpellLaunch::EngineVersion::ENG)?"ENG":"CZE";
    expr = strrep(expr,"%VER%","_VER_");*/

    // parse expression  
    try{
        auto token = cparse::calculator::calculate(expr.c_str(),&vars);
        result = token.asBool();
    }catch(...) {
        m_last_error = string_format("Error parsing expression \"%s\"!",expr);
        return(1);
    }

    return(0);
}

// make initial screen with mod text
// params: title(pos_x,pos_y,align,color_text,shadow_text,text)
int SpellMod::MakeTitle(SpellArchive *arch, std::vector<std::string> &params)
{
    if(params.size() < 6)
    {
        m_last_error = string_format("Wrong params count for command title()!");
        return(1);
    }
    
    std::string img_name = "MAINMENU.LZ";
    std::string pal_name = "MAINMENU.PAL";
    std::string font_name = "FONT_001.FNT";

    // get existing image
    std::vector<uint8_t> lzdata;
    if(arch->GetFile(img_name,lzdata))
    {
        m_last_error = string_format("Missing file %s in source archive!",img_name);
        return(1);
    }
    LZWexpand lze(1000000);
    auto img = lze.Decode(lzdata);
    if(img.empty())
    {
        m_last_error = string_format("Decompressing file %s failed!",img_name);
        return(1);
    }
    int x_size = 640;
    int y_size = 480;
    if(img.size() != x_size*y_size)
    {
        m_last_error = string_format("Wring size of title image! Must be 640x480.");
        return(1);
    }

    // load palette
    std::vector<uint8_t> pal_data;
    if(arch->GetFile(pal_name,pal_data) || pal_data.size() != 3*256)
    {
        m_last_error = string_format("Missing file %s in source archive!",pal_name);
        return(1);
    }
    if(pal_data.size() != 3*256)
    {
        m_last_error = string_format("Invalid size of palette file %s!",pal_name);
        return(1);
    }
    uint8_t(*pal)[3] = (uint8_t(*)[3])pal_data.data();

    // load font
    std::vector<uint8_t> fontdata;
    if(arch->GetFile(font_name,fontdata))
    {
        m_last_error = string_format("Missing file %s in source archive!",font_name);
        return(1);
    }
    std::unique_ptr<SpellFont> font;
    try{
        font = std::make_unique<SpellFont>(fontdata.data(), fontdata.size());
    }catch(const std::runtime_error& error) {
        m_last_error = string_format("Failed loading font file %s!",font_name);
        return(1);
    }

    // parse command parameters
    int x_pos, y_pos;
    if(str2int(params[0],x_pos))
    {
        m_last_error = string_format("Invalid value of x_pos parameter \"%s\"!",params[0]);
        return(1);
    }
    if(str2int(params[1],y_pos))
    {
        m_last_error = string_format("Invalid value of y_pos parameter \"%s\"!",params[1]);
        return(1);    
    }
    auto align = params[2];
    bool is_center = false;
    if(iequals(align,"center"))
        is_center = true;
    else if(!iequals(align,"left"))
    {
        m_last_error = string_format("Invalid value of align parameter \"%s\"!",align);
        return(1);
    }
    std::vector<int> rgb_list(2);
    if(str2int(params[3],rgb_list[0],0,256*256*256-1,16))
    {
        m_last_error = string_format("Invalid value of color parameter \"%s\"! Must be hex number format RRGGBB.",params[2]);
        return(1);
    }
    if(str2int(params[4],rgb_list[1],0,256*256*256-1,16))
    {
        m_last_error = string_format("Invalid value of color parameter \"%s\"! Must be hex number format RRGGBB.",params[2]);
        return(1);
    }
    auto text = params[5];

    // replace option variables
    ReplaceVars(text);
    //text = strrep(text,"%DATE%",get_local_time_str());
    for(auto &opt: m_options)
    {
        auto key = string_format("%%%s%%",opt.label);
        std::string val = string_format("%d",opt.value);
        if(opt.isEnum())
            val = opt.GetEnumValue();
        text = strrep(text, key, val);
    }
    
    

    // find nearest color index in palette
    std::vector<int> color_list;
    for(auto &rgb: rgb_list)
    {
        int rr = (rgb >> 16) & 0xFF;
        int gg = (rgb >> 8) & 0xFF;
        int bb = rgb & 0xFF;
        int min_dist = 256*256*3;
        int color = 0;
        for(int k = 0; k < 256; k++)
        {        
            int dist = ((int)pal[k][0] - rr)*((int)pal[k][0] - rr) + ((int)pal[k][1] - gg)*((int)pal[k][1] - gg) + ((int)pal[k][2] - bb)*((int)pal[k][2] - bb);
            if(dist < min_dist)
            {
                min_dist = dist;
                color = k;
            }
        }
        color_list.push_back(color);
    }

    // calc position
    int x_width = font->GetTextWidth(text);
    int y_font = font->GetHeight();
    if(is_center)
        x_pos = x_pos - x_width/2;
    if(x_pos < 0 || x_pos + x_width >= x_size)
    {
        m_last_error = string_format("Title text wont fit to given x-position!");
        return(1);
    }
    y_pos = y_pos - y_font/2;
    if(y_pos < 0 || y_pos + y_font >= y_size)
    {
        m_last_error = string_format("Title text wont fit to given y-position!");
        return(1);
    }

    // make solid background
    for(int y = y_pos; y < y_pos + y_font; y++)
        std::fill(img.data() + y*x_size + x_pos,img.data() + y*x_size + x_pos + x_width, color_list[1]);
    
    // try render text
    font->Render(img.data(), img.data() + img.size(), x_size, x_pos, y_pos, text,color_list[0],color_list[1],SpellFont::FontShadow::DIAG2);
    
    // compress image back to LZ
    try{
        LZspell(img.data(), img.size(), lzdata);
    }catch(const std::runtime_error& error) {
        m_last_error = string_format("Failed compressing image %s!",img_name);
        return(1);
    }
    
    // replace original image
    if(arch->AddFile(lzdata, img_name, true))
    {
        m_last_error = string_format("Failed replacing image %s in archive!",img_name);
        return(1);
    }
    
    return(0);
}


// various edits to map DEF file
int SpellMod::ProcMapDEFs(std::string& def,SpellUnits* units,bool no_night_vission,bool fix_units)
{
    m_last_error.clear();

    // parse to lines
    auto lines = get_text_lines(def);

    // leave because it's not mission DEF but no error
    if(lines.empty() || !lines[0].starts_with("MissionData"))
        return(0);

    // process all lines
    for(auto& line: lines)
    {
        if(no_night_vission && line.starts_with("NightMission"))
        {
            // disable night vission option
            SpellDefCmd cmd(line);
            if(!cmd.valid)
            {
                // invalid command
                m_last_error = string_format("Possibly somehow incomplete command %s?",cmd.full_command);
                return(1);
            }            
            line = "";
            continue;
        }

        if(fix_units)
        {
            // fix units max HP using JEDNOTKY.DEF limits
            if(!units)
            {
                m_last_error = string_format("Cannot check units consistency without JEDNOTKY.DEF provided.");
                return(1);
            }

            if(line.starts_with("AddUnit") || line.starts_with("AddSpecialUnit"))
            {
                SpellDefCmd cmd(line);
                if(!cmd.valid)
                {
                    // invalid command
                    m_last_error = "Wrong parameters count for command AddUnit() or AddSpecialUnit().";
                    return(1);
                }
                if((cmd.name == "AddUnit" && cmd.parameters.size() != 7) || (cmd.name == "AddSpecialUnit" && cmd.parameters.size() != 6))
                {
                    // invalid params count
                    m_last_error = "Wrong parameters count for command AddUnit() or AddSpecialUnit().";
                    return(1);
                }

                // check unit type
                int unit_type;
                if(str2int(cmd.parameters[1],unit_type,0,units->Count()-1))
                {
                    m_last_error = string_format("Unknown unit type in command \"%s\".",cmd.full_command);
                    return(1);
                }
                auto unit = units->GetUnit(unit_type);
                if(!unit)
                {
                    // unknown unit type
                    m_last_error = string_format("Unknown unit type in command \"%s\".",cmd.full_command);
                    return(1);
                }

                // get HP
                int hp;
                if(str2int(cmd.parameters[4],hp,1,100))
                {
                    m_last_error = string_format("Invalid unit HP in command \"%s\".",cmd.full_command);
                    return(1);
                }
                // fix it to valid range
                hp = std::max(std::min(hp, unit->cnt),1);                              

                // rebuild unit command
                cmd.parameters[4] = string_format("%d",hp);
                line = cmd.name + "(" + merge_text_lines(cmd.parameters,",") + ")";

                continue;
            }

        }

    }

    // merge modified lines
    def = merge_text_lines(lines);

    return(0);
}


// process map DTA files (analyzes used graphical resources)
int SpellMod::ProcMapDTAs(std::vector<uint8_t>& dta,std::string dta_name,SpellArchive *arch)
{
    m_last_error.clear();

    if(!arch)
        return(1);
    auto *fs = arch->m_fs;
    if(!fs)
    {
        m_last_error = string_format("Provided archive is not FS type?");
        return(1);
    }

    uint8_t* data = dta.data();
    uint8_t* dend = data + dta.size();

    if(data + sizeof(uint32_t) > dend)
        return(0); // possibly not map DTA?

    if(data + sizeof(uint32_t) > dend)
        return(0); // possibly not map DTA?
    int L1_offset = *(uint32_t*)data; data += sizeof(uint32_t);
    if(dta.data() + L1_offset > dend)
        return(0); // possibly not map DTA?

    if(data + sizeof(uint32_t) > dend)
        return(0); // possibly not map DTA?
    int L1_count = *(uint32_t*)data; data += sizeof(uint32_t);
    if(L1_count > 4095)
        return(0); // possibly not map DTA?

    // version check
    if(data + sizeof(uint8_t) > dend)
        return(0); // possibly not map DTA?
    if(*data++ != 0x12)
        return(0); // possibly not map DTA?
    // from now on we assume it is map DTA, so any error is fail

    // get map size
    if(data + 2*sizeof(uint16_t) > dend)
    {
        m_last_error = string_format("Failed parsing map DTA file \"%s\"! Possibly corrupted file?",dta_name);
        return(1);
    }
    int x_size = *(int16_t*)data; data += sizeof(uint16_t);
    int y_size = *(int16_t*)data; data += sizeof(uint16_t);

    // get map terrain name
    std::string terr_name;
    if(data_read_str(terr_name,data,dend,13))
    {
        m_last_error = string_format("Failed parsing map DTA file \"%s\"! Possibly corrupted file?",dta_name);
        return(1);
    }

    // skip if different terrain
    if(!iequals(std::filesystem::path(arch->m_name).stem().string(),terr_name))
        return(0);

    // Layer 1: terrain
    int L1_size = L1_count*8;
    if(data + L1_size > dend)
    {
        m_last_error = string_format("Failed parsing map DTA file \"%s\"! Possibly corrupted file?",dta_name);
        return(1);
    }    
    for(int k = 0; k < L1_count; k++)
    {
        // read sprite name
        std::string name;
        if(data_read_str(name,data,dend,8))
        {
            m_last_error = string_format("Failed parsing map DTA file \"%s\"! Possibly corrupted file?",dta_name);
            return(1);
        }
        name += ".DTA";
        // mark as used
        fs->SetUsed(name, true);
    }
    // skip layer data    
    data += x_size*y_size*2;

    // get L2 sprites count
    if(data + sizeof(uint32_t) > dend)
    {
        m_last_error = string_format("Failed parsing map DTA file \"%s\"! Possibly corrupted file?",dta_name);
        return(1);
    }
    int L2_count = *(uint32_t*)data; data += sizeof(uint32_t);
    if(L2_count > 255)
    {
        m_last_error = string_format("Failed parsing map DTA file \"%s\"! Too many L2 unique sprites %d (max 255)?",dta_name,L2_count);
        return(1);
    }
    if(data + L2_count*8 > dend)
    {
        m_last_error = string_format("Failed parsing map DTA file \"%s\"! Possibly corrupted file?",dta_name);
        return(1);
    }

    // load list of used sprites, reindex to global terrain indices	
    for(int k = 0; k < L2_count; k++)
    {
        // read sprite name
        std::string name;
        if(data_read_str(name,data,dend,8))
        {
            m_last_error = string_format("Failed parsing map DTA file \"%s\"! Possibly corrupted file?",dta_name);
            return(1);
        }
        name += ".DTA";
        // mark as used
        fs->SetUsed(name,true);      
    }      

    return(0);
}




// change unit sound class
int SpellMod::SetUnitSound(SpellArchive* arch,std::vector<std::string> par,std::string def_name)
{
    m_last_error.clear();
    if(!arch)
        return(1);

    // try load DEF file units
    std::vector<uint8_t> def_data;
    if(arch->GetFile(def_name,def_data))
    {
        m_last_error = string_format("Definition file %s not found in destination archive!",def_name);
        return(1);
    }

    // try decode units
    std::unique_ptr<SpellUnits> units;
    try {
        units = std::make_unique<SpellUnits>(def_data);
    }catch(const std::runtime_error& error) {
        PrintConsole(string_format("failed! Cannot decode %s in COMMON.FS.\n",def_name));
        return(1);
    }
   
    if(par.size() < 3)
    {
        m_last_error = string_format("Wrong parameters count! At least 3.");
        return(1);
    }     

    // sound class
    std::vector<std::string> classes = {"Report","Move","Hit","SpecialAction","LightAttack","ArmoredAttack","AirAttack"};
    auto class_id = iequals(classes,par[0]);
    if(class_id < 0)
    {
        m_last_error = string_format("Wrong sound class '%s' parameter! Only {%s} allowed.",par[1],merge_text_lines(classes,","));
        return(1);
    }
    auto snd_class = classes[class_id];

    // sound ID
    int sound_id;
    if(str2int(par[1],sound_id,0,89))
    {
        m_last_error = string_format("Wrong sound ID %s parameter!",par[2]);
        return(1);
    }

    // unit ID
    std::vector<std::string> par_id_list(par.begin() + 2, par.end());
    std::vector<int> unit_ids;
    if(str2int(par_id_list,unit_ids,0,units->Count()-1))
    {
        m_last_error = string_format("Wrong unit IDs {%s} parameter!",merge_text_lines(par_id_list,","));
        return(1);
    }

    // modify unit record(s)
    for(auto &unit_id: unit_ids)
    {        
        auto unit = units->GetUnit(unit_id);
        if(!unit)
        {
            m_last_error = string_format("Failed accessing unit #%d record!",unit_id);
            return(1);
        }

        if(snd_class == "Report")
            unit->ssel = sound_id;
        else if(snd_class == "Move")
            unit->smov = sound_id;
        else if(snd_class == "Hit")
            unit->shit = sound_id;
        else if(snd_class == "SpecialAction")
            unit->snd_action_id = sound_id;
        else if(snd_class == "LightAttack")
            unit->slig = sound_id;
        else if(snd_class == "ArmoredAttack")
            unit->sarm = sound_id;
        else if(snd_class == "AirAttack")
            unit->sair = sound_id;
    }

    // try regenerate DEF file
    if(units->GenerateDEF(def_data))
    {
        PrintConsole(string_format("failed generating modified %s.\n",def_name));
        return(1);
    }

    // replace original file
    if(arch->AddFile(def_data,def_name,true))
    {
        m_last_error = string_format("Failed replacing file %s in archive!",def_name);
        return(1);
    }

    return(0);
}



// replace particular units from source
int SpellMod::ReplaceUnits(SpellArchive* dest,SpellArchive *src, std::string name, std::vector<int> &list)
{
    // try load source units
    std::vector<uint8_t> src_units;
    if(src->GetFile(name,src_units))
    {
        m_last_error = string_format("Source file %s not found in source archive!",name);
        return(1);
    }

    // try load destination units
    std::string dest_name = "JEDNOTKY.DEF";
    std::vector<uint8_t> dest_units;
    if(dest->GetFile(dest_name,dest_units))
    {
        m_last_error = string_format("Destination file %s not found in destination archive!",dest_name);
        return(1);
    }

    // identify CZ/EN version
    int size = -1;
    if(src_units.size() % 206 == 0 && dest_units.size() % 206 == 0)
        size = 206;
    else if(src_units.size() % 207 == 0 && dest_units.size() % 207 == 0)
        size = 207;
    else
    {
        m_last_error = string_format("Source/destination files %s have wrong size(s)!",name);
        return(1);
    }

    if(list.empty())
    {
        // copy all units
        dest_units = src_units;
    }
    else
    {
        // sopy selection
        for(auto id: list)
        {
            int ofs = id*size;
            int end = ofs + size;
            if(end > src_units.size() || end > dest_units.size())
            {
                m_last_error = string_format("Unit ID #%d out of range of source or destination data!",id);
                return(1);
            }
            std::memcpy(dest_units.data() + ofs, src_units.data() + ofs, size);
        }
    }
    
    // replace original image
    if(dest->AddFile(dest_units,dest_name,true))
    {
        m_last_error = string_format("Failed replacing file %s in archive!",dest_name);
        return(1);
    }

    return(0);
}

// replace particular units from source
int SpellMod::SwapUnits(SpellArchive* arch,std::pair<int,int> pair)
{
    // try load DEF file units
    std::string dest_name = "JEDNOTKY.DEF";
    std::vector<uint8_t> dest_units;
    if(arch->GetFile(dest_name,dest_units))
    {
        m_last_error = string_format("Definition file %s not found in destination archive!",dest_name);
        return(1);
    }

    // identify CZ/EN version
    int size = -1;
    if(dest_units.size() % 206 == 0)
        size = 206;
    else if(dest_units.size() % 207 == 0)
        size = 207;
    else
    {
        m_last_error = string_format("Definition file %s have wrong size(s)!",dest_name);
        return(1);
    }

    if(pair.first >= dest_units.size())
    {
        m_last_error = string_format("Unit A #%d out of range of definition data!",pair.first);
        return(1);
    }
    if(pair.second >= dest_units.size())
    {
        m_last_error = string_format("Unit B #%d out of range of definition data!",pair.second);
        return(1);
    }

    // swap records
    int ofs_a = pair.first*size;
    int ofs_b = pair.second*size;
    std::vector<uint8_t> temp_a(dest_units.begin() + ofs_a,dest_units.begin() + ofs_a + size);
    std::vector<uint8_t> temp_b(dest_units.begin() + ofs_b,dest_units.begin() + ofs_b + size);
    dest_units.erase(dest_units.begin() + ofs_a,dest_units.begin() + ofs_a + size);
    dest_units.insert(dest_units.begin()+ ofs_a, temp_b.begin(), temp_b.end());
    dest_units.erase(dest_units.begin() + ofs_b,dest_units.begin() + ofs_b + size);
    dest_units.insert(dest_units.begin()+ ofs_b,temp_a.begin(),temp_a.end());

    // replace original image
    if(arch->AddFile(dest_units,dest_name,true))
    {
        m_last_error = string_format("Failed replacing file %s in archive!",dest_name);
        return(1);
    }

    return(0);
}

// swap unit IDs within map definition files
int SpellMod::SwapMapUnits(std::string &def, SpellUnits *units, std::map<int,int> &swap_map_units_list)
{
    // parse to lines
    auto lines = get_text_lines(def);

    // leave because it's not mission DEF but no error
    if(lines.empty() || !lines[0].starts_with("MissionData"))
        return(0);
    
    // process all lines
    for(auto& line: lines)
    {
        if(line.starts_with("AddUnit") || line.starts_with("AddSpecialUnit"))
        {
            SpellDefCmd cmd(line);
            if(!cmd.valid)
            {
                // invalid command
                m_last_error = "Possibly somehow incomplete command AddUnit() or AddSpecialUnit()?";
                return(1);
            }
            if((cmd.name == "AddUnit" && cmd.parameters.size() != 7) || (cmd.name == "AddSpecialUnit" && cmd.parameters.size() != 6))
            {
                // invalid params count
                m_last_error = "Wrong parameters count for command AddUnit() or AddSpecialUnit().";
                return(1);
            }                 

            // check original unit type
            int orig_unit_type = std::atoi(cmd.parameters[1].c_str());
            auto orig_unit = units->GetUnit(orig_unit_type);
            if(!orig_unit)
            {
                // unknown unit type
                m_last_error = string_format("Unknown unit type in command \"%s\".",cmd.full_command);
                return(1);
            }

            // get original health
            double health = (double)std::atoi(cmd.parameters[4].c_str()) / (double)orig_unit->cnt;
            
            // try get new unit type based on provided swap pairs
            int new_unit_type = -1;
            auto it = swap_map_units_list.find(orig_unit_type);
            if(it == swap_map_units_list.end())
                it = std::find_if(swap_map_units_list.begin(),swap_map_units_list.end(),[orig_unit_type](const auto& item) {return(item.second == orig_unit_type);});
            if(it == swap_map_units_list.end())
                continue;
            if(it->first == orig_unit_type)
                new_unit_type = it->second;
            else
                new_unit_type = it->first;
            
            // randomize unit type			            
            auto unit = units->GetUnit(new_unit_type);
            if(!unit)
            {
                // random unit ID not found
                m_last_error = string_format("Unknown new unit type %d in unit swap function for command \"%s\".",new_unit_type,cmd.sub_full_command);
                return(1);
            }
            // fix health
            int unit_health = std::max((int)(std::min(health,1.0)*(double)unit->cnt),1);

            // rebuild unit command
            cmd.parameters[1] = string_format("%d",new_unit_type);
            cmd.parameters[4] = string_format("%d",unit_health);
            line = cmd.name + "(" + merge_text_lines(cmd.parameters,",") + ")";

            continue;
        }
    }

    // merge modified lines
    def = merge_text_lines(lines);

    return(0);
}

// swap unit IDs within level definition files
int SpellMod::SwapLevelUnits(std::string& def,SpellUnits* units,std::map<int,int>& swap_map_units_list)
{
    // parse to lines
    auto lines = get_text_lines(def);

    // leave because it's not level DEF but no error
    if(lines.empty() || !lines[0].starts_with("LevelInit"))
        return(0);

    // process all lines
    for(auto& line: lines)
    {
        if(line.starts_with("Army"))
        {
            SpellDefCmd cmd(line);
            if(!cmd.valid)
            {
                // invalid command
                m_last_error = "Possibly somehow incomplete command Army()?";
                return(1);
            }
           
            // for each listed unit:
            std::vector<int> army_ids;
            if(str2int(cmd.parameters,army_ids,0,units->Count()-1))
            {
                // invalid command
                m_last_error = string_format("Some of the units in Army() command not recognized in command \"%s\".",line);
                return(1);
            }
            for(auto &orig_unit_type: army_ids)
            {
                // check original unit type
                auto orig_unit = units->GetUnit(orig_unit_type);
                if(!orig_unit)
                {
                    // unknown unit type
                    m_last_error = string_format("Unknown unit type #%d for command \"%s\".",orig_unit_type,cmd.full_command);
                    return(1);
                }

                // try get new unit type based on provided swap pairs
                int new_unit_type = -1;
                auto it = swap_map_units_list.find(orig_unit_type);
                if(it == swap_map_units_list.end())
                    it = std::find_if(swap_map_units_list.begin(),swap_map_units_list.end(),[orig_unit_type](const auto& item) {return(item.second == orig_unit_type);});
                if(it == swap_map_units_list.end())
                    continue;
                if(it->first == orig_unit_type)
                    new_unit_type = it->second;
                else
                    new_unit_type = it->first;

                // swap unit type
                auto unit = units->GetUnit(new_unit_type);
                if(!unit)
                {
                    // random unit ID not found
                    m_last_error = string_format("Unknown new unit type #%d in unit swap function for command \"%s\".",new_unit_type,cmd.sub_full_command);
                    return(1);
                }
                orig_unit_type = new_unit_type;
            }
            // replace command data
            line = cmd.name + "(" + merge_vector(army_ids,",") + ")";
        }
    }

    // merge modified lines
    def = merge_text_lines(lines);

    return(0);
}


// filter graphical resouce links based on available fsu archive content
int SpellMod::FilterUnitsResources(SpellUnits* units, SpellArchive *fsu)
{
    for(auto &unit: units->GetUnits())
    {
        if(!unit->die_anim_name.empty() && !fsu->ExistFile(unit->die_anim_name))
            unit->die_anim_name.clear();
        if(!unit->action_fsu_name.empty() && !fsu->ExistFile(unit->action_fsu_name))
            unit->action_fsu_name.clear();
        if(!unit->anim_atack_light_name.empty() && !fsu->ExistFile(unit->anim_atack_light_name))
            unit->anim_atack_light_name.clear();
        if(!unit->anim_atack_armor_name.empty() && !fsu->ExistFile(unit->anim_atack_armor_name))
            unit->anim_atack_armor_name.clear();
        if(!unit->anim_atack_air_name.empty() && !fsu->ExistFile(unit->anim_atack_air_name))
            unit->anim_atack_air_name.clear();
    }
    return(0);
}


// runtime conversion of video files extensions in video commands in both level and mission DEF files
int SpellMod::ConvertVideoNames(std::string& def,bool eng_to_cz)
{
    // parse to lines
    auto lines = get_text_lines(def);

    // leave because it's not valid DEF but no error
    if(lines.empty() || (!lines[0].starts_with("LevelInit") && !lines[0].starts_with("MissionData")))
        return(0);

    // process all lines
    for(auto& line: lines)
    {
        // for each video related command
        if(line.starts_with("PlayStartCANAnim") || line.starts_with("PlayEndCANAnim") 
            || line.starts_with("PlayStartDeltaAnim") || line.starts_with("PlayEndDeltaAnim") 
            || line.starts_with("PlayCANAnimation"))
        {
            // try parse command
            SpellDefCmd cmd(line);
            if(!cmd.valid)
            {
                // invalid command
                m_last_error = string_format("Possibly somehow incomplete command \"%s\"?",line);
                return(1);
            }
            if(cmd.parameters.size() != 1)
            {
                m_last_error = string_format("Wrong params count for command \"%s\"?",line);
                return(1);
            }
            auto video_name = cmd.parameters[0];

            // can anim?
            bool is_can = cmd.name == "PlayStartCANAnim" || cmd.name == "PlayEndCANAnim" || cmd.name == "PlayCANAnimation";
                    
            // swap video file extensions
            if(eng_to_cz && is_can)
                video_name = std::filesystem::path(video_name).stem().concat(".CAN").string();
            if(eng_to_cz && !is_can)
                video_name = std::filesystem::path(video_name).stem().concat(".DPK").string();
            if(!eng_to_cz)
                video_name = std::filesystem::path(video_name).stem().concat(".SMK").string();

            // rebuild command
            line = cmd.name + "(" + video_name + ")";
        }
    }

    // merge modified lines
    def = merge_text_lines(lines);

    return(0);
}

// modify UPGROUPS.DEF file
int SpellMod::ModUpgoups(SpellArchive *arch, std::vector<std::string> par, std::string def_name)
{
    m_last_error.clear();
    if(!arch)
        return(1);
    
    // try get DEF file    
    std::vector<uint8_t> data;
    if(arch->GetFile(def_name,data))
    {
        m_last_error = arch->GetLastError();
        return(1);
    }    
    auto lines = get_text_lines(data);

    // check format
    if(std::ranges::find_if(lines, [](std::string &line){return(line.starts_with("UpgradeGroups"));}) == lines.end())
    {
        m_last_error = string_format("%s is probably not correct file! Does not contain UpgradeGroups class.",def_name);
        return(1);
    }

    if(par.size() < 2)
    {
        m_last_error = string_format("Wrong params count! Must be at least 2.");
        return(1);
    }
    
    bool is_add = false;
    if(iequals(par[1],"ADD"))
        is_add = true;
    else if(!iequals(par[1],"REM"))    
    {
        m_last_error = string_format("Second parameter must be ADD or REM!");
        return(1);
    }
    if(is_add & par.size() < 3)
    {
        m_last_error = string_format("Missing unit index(es) parameter(s)!");
        return(1);
    }
    bool is_all = par.size() < 3;

    std::vector<std::string> classes = {"Infantry","Tanks","Radars","Artillery","Transport","Aerial","Other"};
    auto class_id = iequals(classes, par[0]);
    if(class_id < 0)
    {
        m_last_error = string_format("First parameter must be {%s}!", merge_text_lines(classes,";"));
        return(1);
    }

    std::vector<std::string> list(par.begin() + 2,par.end());
    std::vector<int> ids;
    if(str2int(list,ids,0,89))
    {
        m_last_error = string_format("Error parsing units list {%s}!",merge_text_lines(list,";"));
        return(1);
    }

    // process lines
    for(auto &line: lines)
    {
        // parse command
        SpellDefCmd cmd(line);
        if(!cmd.valid || cmd.name != "UnitsToGroup")
            continue;

        if(cmd.parameters.size() < 1)
        {
            m_last_error = string_format("Possibly invalid UPGROUPS.DEF command \"%s\"!",cmd.full_command);
            return(1);
        }

        auto def_class_id = iequals(classes,cmd.parameters[0]);
        if(def_class_id < 0)
        {
            m_last_error = string_format("Second parameter in command \"%s\" must be {%s}!",cmd.full_command,merge_text_lines(classes,";"));
            return(1);
        }
        if(class_id != def_class_id)
            continue;
        // found matching class

        std::vector<std::string> list(cmd.parameters.begin() + 1,cmd.parameters.end());
        std::vector<int> def_ids;
        if(str2int(list, def_ids, 0, 89))
        {
            m_last_error = string_format("Error parsing units list in command \"%s\"!",cmd.full_command);
            return(1);
        }

        if(is_add)
        {
            // add units
            def_ids.insert(def_ids.end(), ids.begin(), ids.end());
            std::ranges::sort(def_ids);
            auto it = std::ranges::unique(def_ids);
            def_ids.erase(it.begin(), it.end());
        }
        else
        {
            // remove units
            if(is_all)
                def_ids.clear();
            else
                std::erase_if(def_ids, [ids](int &item){ return(std::ranges::find(ids,item) != ids.end());});
        }
        
        // rebuild command
        line = cmd.name + "(" + cmd.parameters[0] + "," + merge_vector(def_ids,",") + ")";
    }

    // rebuild DEF file
    auto def = merge_text_lines(lines);

    // write file back
    if(arch->AddFile(def,def_name,true))
    {
        m_last_error = arch->GetLastError();
        return(1);
    }

    return(0);
}



// mod unit walk animations to reverse direction
int SpellMod::UnitsMoonwalk(SpellUnits *units, SpellArchive* fsu)
{
    if(!units || !fsu || !fsu->m_fsu)
        return(1);      

    for(auto &gr: fsu->m_fsu->m_list)
        for(auto &spr: gr->list)
            spr.user = 0;

    // for each unit
    for(auto &unit: units->GetUnits())
    {
        if(!unit->isWalk())
            continue;

        auto gr = fsu->m_fsu->GetResource(unit->gra);
        if(!gr)
            continue;

        bool troll = false;
        if(unit->type_id == 97)
            troll = true;
            
        
        if(gr->stat.slopes != 1 || gr->stat.azimuths != 16)
            continue;        
        if(gr->anim.slopes != 0 || gr->anim.azimuths != 8)
            continue;


        // rotate statics
        /*for(auto &spr: gr->list)
        {
            if(spr.name.size() != 3)
                continue;
            if(!wildcmp("F0?",spr.name) || spr.user)
                continue;
            spr.name[2] = num2hex((hex2num(spr.name[2]) + 8) % 16);
            spr.user = 1;
        }*/

        // rotate anims
        for(auto &spr: gr->list)
        {
            if(spr.name.size() != 3)
                continue;
            if(!wildcmp("0??",spr.name) || spr.user)
                continue;
            spr.name[2] = num2hex((hex2num(spr.name[2]) + 8) % 16);
            spr.user = 1;
        }                        

        continue;
    }

    return(0);
}



// try load mod DEF file
int SpellMod::BuildMod(Config& config, bool allow_restore)
{
    auto mod_dir = config.mod_path.parent_path();
    m_ver = config.ver;

    // first check if there is unrestored stuff and restore it
    bool something_to_restore;
    CheckRestoreMod(config,something_to_restore);
    if(something_to_restore && !allow_restore)
    {
        PrintConsole("Building mod ... failed! There is unrestored mod. Restore mod first.\n");
        return(1);
    }
    if(something_to_restore)
    {
        int err = RestoreMod(config);
        if(err)
            return(err);
    }

    PrintConsole("Building mod ...\n");
    
    // basic parse of DEF file
    if(LoadDEF(config))
        return(1);

    // check MAKE folder
    auto path = GetPath("MAKE");
    if(!path->isValid())
        return(1);
    auto make_dir = path->path;
        
    // parse SRC section (optional)
    PrintConsole(" - Parsing SRC section ... ");
    SpellModCmdList cmd_list;
    GetClass(m_def,"SRC",cmd_list);
    for(auto& cmd: cmd_list)
    {
        std::string var_name;
        std::string var_value;
        if(cmd.isAssign(var_name,var_value))
        {
            // likely path assign
            auto path = std::filesystem::path(var_value).lexically_normal();            
            if(!AddPath(var_name,path))
            {
                PrintConsole("failed! Line %d: adding path \"%s\".\n",cmd.m_line,cmd.m_raw);
                return(1);
            }
        }
        else
        {
            PrintConsole("failed! Line %d: uknown command \"%s\".\n",cmd.m_line,cmd.m_raw);
            return(1);
        }
    }
    PrintConsole("done.\n");

    // parse archive section(s)
    std::vector<std::string> archive_names = {"UNITS.FSU", "T11.FS", "PUST.FS", "DEVAST.FS", "COMMON.FS", "TEXTS.FS", "SAMPLES.FS", "MUSIC.FS", "RESEARCH.FS", "INFO.FS", "SPEAKER.FS", "MOVIE.FS"};
    for(auto &arch_name: archive_names)
    {
        // target archive absolute path
        auto arch_path = make_dir / arch_name;
        bool is_common = arch_name == "COMMON.FS";

        // try find original archive path
        std::filesystem::path org_path = "";
        auto org_p_path = ParsePath(std::filesystem::path("%SPELLANY%") / "data" /arch_name);
        if(org_p_path.isValid())
        {
            if(std::filesystem::exists(org_p_path.path))
                org_path = org_p_path.path;
            else if(std::filesystem::exists(org_p_path.alt_path))
                org_path = org_p_path.alt_path;
        }
        bool is_units_fsu = (arch_name == "UNITS.FSU");

        PrintConsole(" - Building archive %s ... ",arch_name);

        // make blank archive
        SpellArchive* arch = MakeArchive(arch_name,(is_units_fsu)?SpellArchive::Type::FSU:SpellArchive::Type::FS);
        if(!arch)
        {
            PrintConsole("failed! %s\n",m_last_error);
            return(1);
        }
        // preset target path and game original path
        arch->m_save_path = arch_path;
        arch->m_orig_path = org_path;

        // try load archive definition class        
        if(GetClass(m_def,arch_name,cmd_list))
        {
            // this archive is not to be modified, but we need to load it anyway for further processing
            arch->Clear();            
            if(!org_path.empty() && arch->Load(org_path))
            {
                PrintConsole("failed! %s\n",m_last_error);
                return(1);
            }
            if(arch)
                arch->m_name = arch_name;

            PrintConsole(" skipping (no mod)\n");
            continue;
        }             

        // cleanup local variables
        ClearVars();        

        
        bool glob_replace = 0;
        bool is_optional = false;
        bool units_moonwalk = false;
        std::map<int,int> swap_map_units_list;
        std::string convert_target = "";

        // section exists
        for(auto& cmd: cmd_list)
        {
            std::string var_name;
            std::string var_value;
            std::string cmd_rest;
            std::vector<std::string> par_list;
            if(cmd.isAssign(var_name,var_value))
            {
                // var assign
                ReplaceVars(var_value);

                if(var_name == "replace")
                    glob_replace = std::atoi(var_value.c_str());
                else if(var_name == "optional")
                    is_optional = std::atoi(var_value.c_str());                
                else
                {
                    // define local variable
                    if(AddVar(var_name, var_value))
                    {
                        PrintConsole("failed! Line %d: cannot add local variable in command \"%s\". %s\n",cmd.m_line,cmd.m_raw,m_last_error);
                        return(1);
                    }
                }
            }
            else if(cmd.isFunction(var_name, par_list,cmd_rest))
            {
                // function command

                // replace local variable
                for(auto &par: par_list)
                    ReplaceVars(par);

                if(var_name == "if")
                {
                    // process if() conditional
                    if(par_list.size() != 1)
                    {
                        PrintConsole("failed! Line %d: wrong condition for command \"%s\".\n",cmd.m_line,cmd.m_raw);
                        return(1);
                    }
                    bool result;
                    if(ParseExpression(par_list[0],result))
                    {
                        PrintConsole("failed! Line %d: parsing conditional failed for command \"%s\" (%s).\n",cmd.m_line,cmd.m_raw,m_last_error);
                        return(1);
                    }
                    if(!result)
                        continue;                    
                    cmd.m_cmd = cmd_rest;
                    if(!cmd.isFunction(var_name,par_list,cmd_rest))
                    {
                        PrintConsole("failed! Line %d: missing or crippled conditional command \"%s\".\n",cmd.m_line,cmd.m_raw);
                        return(1);
                    }
                }

                if(var_name == "error")
                {
                    // error message:
                    //   error(error_text)
                    if(par_list.size() != 1)
                    {
                        PrintConsole("failed! Line %d: wrong parameters count in command \"%s\".\n",cmd.m_line,cmd.m_raw);
                        return(1);
                    }
                    PrintConsole("failed! Line %d: error() command: %s\n",cmd.m_line,par_list[0]);
                    return(1);                    
                }
                else if(var_name == "title")
                {
                    // make main menu title:
                    //   title(x_pos,y_pos,text_color,shadow_color,text)
                    if(!is_common)
                    {
                        PrintConsole("failed! Line %d: title() command must be placed in COMMON.FS archive.\n",cmd.m_line);
                        return(1);
                    }
                    if(MakeTitle(arch, par_list))
                    {
                        PrintConsole("failed! Line %d: command \"%s\" failed with error: %s\n",cmd.m_line,cmd.m_raw,m_last_error);
                        return(1);
                    }
                }
                else if(var_name == "rem")
                {
                    // remove file(s) from archive:
                    //   rem(wild_card)
                    if(par_list.size() != 1)
                    {
                        PrintConsole("failed! Line %d: wrong parameters count for command \"%s\".\n",cmd.m_line,cmd.m_raw);
                        return(1);
                    }

                    // list to remove
                    std::vector<std::string> list;
                    for(auto &file: arch->GetItemNames())
                        if(wildcmp(par_list[0],file))
                            list.push_back(file);

                    // now try remove
                    for(auto &name: list)
                        if(arch->RemoveFile(name,true))
                        {
                            PrintConsole("failed! Line %d: removing archive resource \"%s\" for command \"%s\".\n",cmd.m_line,name,cmd.m_raw);
                            return(1);
                        }
                }
                else if(var_name == "copyunits")
                {
                    // copy units from source file to JEDNOTKY.DEF with optional filter
                    //   copyunits(source_archive,source_file_name,optional_list)
                    if(!is_common)
                    {
                        PrintConsole("failed! Line %d: copyunits() command must be placed in COMMON.FS archive.\n",cmd.m_line);
                        return(1);
                    }                    
                    if(par_list.size() < 2 || par_list.size() > 3)
                    {
                        PrintConsole("failed! Line %d: wrong params count in command \"%s\".\n",cmd.m_line,cmd.m_raw);
                        return(1);
                    }
                    auto src_path = par_list[0];
                    auto src_name = par_list[1];
                    std::vector<int> unit_list;
                    if(par_list.size() == 3)
                    {
                        auto toks = regexp_get(par_list[2],"^\\{(.*)\\}$");
                        if(toks.size() != 1)
                        {
                            PrintConsole("failed! Line %d: wrong format of units list in command \"%s\". Must be semicolon list in {}.\n",cmd.m_line,cmd.m_raw);
                            return(1);
                        }
                        toks = str_split(toks[0],';',true);
                        for(auto &vv: toks)
                        {
                            int val;
                            if(str2int(vv,val,0))
                            {
                                PrintConsole("failed! Line %d: wrong format of units list in command \"%s\". Must be semicolon list in {}.\n",cmd.m_line,cmd.m_raw);
                                return(1);
                            }
                            unit_list.push_back(val);
                        }                        
                    }

                    // parse source path (expand vars)                    
                    auto parsed_path = ParsePath(src_path);
                    if(!parsed_path.isValid())
                    {
                        // parsing path for add() command failed
                        PrintConsole("failed! Line %d: parsing source path failed in command \"%s\".\n",cmd.m_line,cmd.m_raw);
                        return(1);
                    }

                    // try load source archive
                    auto src = LoadArchive(parsed_path,SpellArchive::Type::FS);
                    if(!src)
                    {
                        // loading source data for add() command failed
                        PrintConsole("failed! Line %d: loading source data failed in command \"%s\".\n %s\n",cmd.m_line,cmd.m_raw,m_last_error);
                        return(1);
                    }                                                       

                    // try replace units
                    if(ReplaceUnits(arch,src,src_name,unit_list))
                    {
                        PrintConsole("failed! Line %d: copying units data in command \"%s\".\n %s\n",cmd.m_line,cmd.m_raw,m_last_error);
                        return(1);
                    }
                    
                }
                else if(var_name == "swapmapunits")
                {
                    // swap units IDs in all maps
                    //   swapmapunits(unit_a,unit_b)
                    if(!is_common)
                    {
                        PrintConsole("failed! Line %d: swapmapunits() command must be placed in COMMON.FS archive.\n",cmd.m_line);
                        return(1);
                    }
                    if(par_list.size() != 2)
                    {
                        PrintConsole("failed! Line %d: wrong params count in command \"%s\".\n",cmd.m_line,cmd.m_raw);
                        return(1);
                    }
                    std::pair<int,int> pair;
                    if(str2int(par_list[0],pair.first,0,89) || str2int(par_list[1],pair.second,0,89))
                    {
                        PrintConsole("failed! Line %d: wrong param values in command \"%s\".\n",cmd.m_line,cmd.m_raw);
                        return(1);
                    }
                    // just place swap pairs to the list
                    swap_map_units_list.insert(pair);                    

                }
                else if(var_name == "swapunits")
                {
                    // swap units records within JEDNOTKY.DEF file
                    //   swapunits(unit_a,unit_b)
                    if(!is_common)
                    {
                        PrintConsole("failed! Line %d: swapunits() command must be placed in COMMON.FS archive.\n",cmd.m_line);
                        return(1);
                    }
                    if(par_list.size() != 2)
                    {
                        PrintConsole("failed! Line %d: wrong params count in command \"%s\".\n",cmd.m_line,cmd.m_raw);
                        return(1);
                    }
                    std::pair<int,int> pair;
                    if(str2int(par_list[0],pair.first,0,89) || str2int(par_list[1],pair.second,0,89))
                    {
                        PrintConsole("failed! Line %d: wrong param values in command \"%s\".\n",cmd.m_line,cmd.m_raw);
                        return(1);
                    }
                    if(SwapUnits(arch, pair))
                    {
                        PrintConsole("failed! Line %d: swaping unit recirds data in command \"%s\".\n %s\n",cmd.m_line,cmd.m_raw,m_last_error);
                        return(1);
                    }
                }
                else if(var_name == "unitsound")
                {
                    // modify unit(s) sound class
                    //   unitsound(sound_class_name, sound_class_id, unit_ids_list)
                    if(!is_common)
                    {
                        PrintConsole("failed! Line %d: %s() command must be placed in COMMON.FS archive.\n",cmd.m_line,var_name);
                        return(1);
                    }
                    if(SetUnitSound(arch,par_list))
                    {
                        PrintConsole("failed! Line %d: \"%s\" command processing error: %s.\n",cmd.m_line,cmd.m_raw,m_last_error);
                        return(1);
                    }
                }
                else if(var_name == "unitsmoonwalk")
                {
                    // reverse walk direction for units
                    //   unitsmoonwalk()
                    if(!is_common)
                    {
                        PrintConsole("failed! Line %d: %s() command must be placed in COMMON.FS archive.\n",cmd.m_line,var_name);
                        return(1);
                    }
                    if(par_list.size())
                    {
                        PrintConsole("failed! Line %d: %s() command must have no parameters.\n",cmd.m_line,var_name);
                        return(1);
                    }
                    units_moonwalk = true;
                }
                else if(var_name == "upgroups")
                {
                    // modify UPGROUPS.DEF
                    //   upgroups(unit_class_name, operation, list_of_unit_ids)
                    if(!is_common)
                    {
                        PrintConsole("failed! Line %d: %s() command must be placed in COMMON.FS archive.\n",cmd.m_line,var_name);
                        return(1);
                    }
                    if(ModUpgoups(arch, par_list))
                    {                        
                        PrintConsole("failed! Line %d: \"%s\" command processing error: %s.\n",cmd.m_line,cmd.m_raw,m_last_error);
                        return(1);
                    }
                }
                else if(var_name == "convert")
                {
                    // convert engine format:
                    //   convert(target_lang)
                    if(!is_common)
                    {
                        PrintConsole("failed! Line %d: convert() command must be placed in COMMON.FS archive.\n",cmd.m_line);
                        return(1);
                    }
                    if(par_list.size() != 1)
                    {
                        PrintConsole("failed! Line %d: wrong params count in command \"%s\".\n",cmd.m_line,cmd.m_raw);
                        return(1);
                    }
                    if(par_list[0] != "EN" && par_list[0] != "ENG" && par_list[0] != "CZ" && par_list[0] != "CZE")
                    {
                        PrintConsole("failed! Line %d: wrong parameter value in command \"%s\".\n",cmd.m_line,cmd.m_raw);
                        return(1);
                    }                    
                    convert_target = par_list[0];

                }
                else if(var_name == "copy")
                {
                    // copy single file with renaming: 
                    //   copy(source_archive,source_file_name,dest_file_name)
                    //   copy(ADD,source_archive,source_file_name,dest_file_name)
                    //   copy(NEW,source_archive,source_file_name,dest_file_name)

                    std::string mode = (glob_replace)?"ALL":"NEW";
                    if(par_list.size() > 4 || par_list.size() < 3)
                    {
                        // wrong parameters count for add() command
                        PrintConsole("failed! Line %d: wrong params count is command \"%s\".\n",cmd.m_line,cmd.m_raw);
                        return(1);
                    }
                    if(par_list.size() == 4)
                    {
                        if(par_list[0] == "NEW" || par_list[0] == "ADD")
                            mode = par_list[0];
                        else
                        {
                            // unknown mode parameter for add() command
                            PrintConsole("failed! Line %d: unknown copy mode \"%s\" in command \"%s\".\n",cmd.m_line,mode,cmd.m_raw);
                            return(1);
                        }
                        par_list.erase(par_list.begin() + 0);
                    }
                    auto path = par_list[0];
                    auto src_name = par_list[1];
                    auto dest_name = par_list[2];
                    bool replace = (mode == "ALL");

                    // parse source path (expand vars)                    
                    auto parsed_path = ParsePath(path);
                    if(!parsed_path.isValid())
                    {
                        // parsing path for add() command failed
                        PrintConsole("failed! Line %d: parsing source path failed in command \"%s\".\n",cmd.m_line,cmd.m_raw);
                        return(1);
                    }
                    
                    // try load source archive
                    SpellArchive::Type arch_type = SpellArchive::Type::AUTO;                    
                    if(is_units_fsu)
                        arch_type = SpellArchive::Type::FSU;
                    if(!std::filesystem::exists(parsed_path.path) && !std::filesystem::exists(parsed_path.alt_path) && is_optional)
                        continue; // optional mode: skip
                    auto src = LoadArchive(parsed_path,arch_type);
                    if(!src)
                    {
                        // loading source data for add() command failed
                        PrintConsole("failed! Line %d: loading source data failed in command \"%s\".\n%s\nIf the path should be optional, consider adding switch \"optional=1;\".",cmd.m_line,cmd.m_raw,m_last_error);
                        return(1);
                    }
                                                           
                    // try copy file
                    if(arch->AddFile(*src,src_name,replace,dest_name))
                    {
                        // adding file to archive in add() command failed
                        PrintConsole("failed! Line %d: copying file \"%s\" to \"%s\" in command \"%s\".\n%s\n",cmd.m_line,src_name,dest_name,cmd.m_raw,arch->GetLastError());
                        return(1);
                    }
                }
                else if(var_name == "add")
                {
                    // add stuff
                    std::string path = "";
                    std::string mode = (glob_replace)?"ALL":"NEW";
                    std::string wild = "*";
                    if(par_list.size() == 3)
                    {
                        // add(mode, path, wildcard)
                        mode = par_list[0];
                        path = par_list[1];
                        mode = par_list[2];
                    }
                    else if(par_list.size() == 2)
                    {
                        if(par_list[0] == "ALL" || par_list[0] == "NEW")
                        {
                            // add(mode, path)
                            mode = par_list[0];
                            path = par_list[1];
                        }
                        else
                        {
                            // add(path, wildcard)
                            path = par_list[0];
                            wild = par_list[1];
                        }
                    }
                    else if(par_list.size() == 1)
                    {
                        // add(path)
                        path = par_list[0];
                    }
                    else
                    {
                        // wrong parameters count for add() command
                        PrintConsole("failed! Line %d: wrong params combination is command \"%s\".\n",cmd.m_line,cmd.m_raw);
                        return(1);
                    }
                    if(mode != "ALL" && mode != "NEW")
                    {
                        // unknown mode parameter for add() command
                        PrintConsole("failed! Line %d: unknown mode \"%s\" in command \"%s\".\n",cmd.m_line,mode,cmd.m_raw);
                        return(1);
                    }
                    bool replace = (mode == "ALL");
                    
                    // parse path (expand vars)
                    auto parsed_path = ParsePath(path);
                    if(!parsed_path.isValid())
                    {
                        // parsing path for add() command failed
                        PrintConsole("failed! Line %d: parsing source path failed in command \"%s\".\n",cmd.m_line,cmd.m_raw);
                        return(1);
                    }
                    
                    // load source archive
                    SpellArchive::Type arch_type = SpellArchive::Type::AUTO;
                    if(is_units_fsu)
                        arch_type = SpellArchive::Type::FSU;
                    if(!std::filesystem::exists(parsed_path.path) && !std::filesystem::exists(parsed_path.alt_path) && is_optional)
                        continue; // optional mode: skip
                    auto src = LoadArchive(parsed_path,arch_type);
                    if(!src)
                    {
                        // loading source data for add() command failed
                        PrintConsole("failed! Line %d: loading source data failed in command \"%s\".\n%s\nIf the path should be optional, consider adding switch \"optional=1;\".",cmd.m_line,cmd.m_raw,m_last_error);
                        return(1);
                    }                    

                    // add stuff
                    int count = 0;
                    for(auto &name: src->GetItemNames())
                    {
                        if(!wildcmp(wild, name))
                            continue;                        
                        if(arch->AddFile(*src, name, replace))
                        {
                            // adding file to archive in add() command failed
                            PrintConsole("failed! Line %d: adding file \"%s\" in command \"%s\".\n%s\n",cmd.m_line,name,cmd.m_raw,arch->GetLastError());
                            return(1);
                        }
                        count++;
                    }
                    if(!is_optional && !count && !iswild(wild))
                    {
                        // source file in add() command not found
                        PrintConsole("failed! Line %d: source file \"%s\" not found in command \"%s\".\n",cmd.m_line,wild,cmd.m_raw);
                        return(1);
                    }

                }
                else
                {
                    // unknown command
                    PrintConsole("failed! Line %d: unknown command \"%s\".\n",cmd.m_line,cmd.m_raw);
                    return(1);
                }
            }
            else
            {
                // unknown command
                PrintConsole("failed! Line %d: unknown command \"%s\".\n",cmd.m_line,cmd.m_raw);
                return(1);
            }
        } // for each command

        
        if(is_common)
        {
            // get last archive
            SpellArchive ref_arch;
            if(!ref_arch.Load(arch_path))
            {                
                // for each possible map DTA:
                for(auto& name: ref_arch.GetItemNames())
                {
                    // get old DTA map metadata
                    std::string key = "*.DTI";
                    if(!wildcmp(key,name))
                        continue;
                    std::string infotxt;
                    if(ref_arch.GetFile(name,infotxt))
                    {
                        PrintConsole("failed! Failed reading DTA metadata file \"%s\" in last COMMON.FS build.\n",name);
                        return(1);
                    }
                    auto info = get_text_lines(infotxt);
                    auto dta_name = info_get_string(info,"map_dta_name");
                    auto dta_hash = info_get_uint64(info,"hash");
                    if(dta_name.empty())
                        continue;

                    // try get new DTA file
					std::vector<uint8_t> dta;
                    if(arch->GetFile(dta_name,dta))
                        continue;

                    // new DTA map hash
                    std::hash<std::string> hash;
                    std::string str(dta.begin(),dta.end());
                    auto old_hash = hash(str);

                    // new DTA not matching old one, so keep new one, discard metadata
                    if(old_hash != dta_hash)
                        continue;

					// keep old DTA metadata
                    if(arch->AddFile(infotxt,name,true))
                    {
						PrintConsole("failed! Failed writing map DTA metadata file \"%s\" to COMMON.FS.\n", name);
						return(1);
                    }

					// keep old DTA map file
                    if(ref_arch.GetFile(dta_name,dta))
                        continue;
					if(arch->AddFile(dta, dta_name, true))
                    {
                        PrintConsole("failed! Failed writing map DTA file \"%s\" to COMMON.FS.\n", name);
						return(1);
                    }
                }                
            }           
        }

          
        // randomizers and/or swappers?
        if(is_common && (
                config.randomize != RandomizerMode::OFF ||
                !swap_map_units_list.empty() ||
                !convert_target.empty() ||
                config.no_night_vission ||
                config.trees_rand ||
                config.check_maps ||
                units_moonwalk
            ))
        {
            
            srand_init();

            // parse units definition
            std::vector<uint8_t> data;
            if(arch->GetFile("JEDNOTKY.DEF",data))
            {
                // unknown command
                PrintConsole("failed! Cannot find file JEDNOTKY.DEF in COMMON.FS.\n");
                return(1);
            }
            std::unique_ptr<SpellUnits> units;
            try{
                units = std::make_unique<SpellUnits>(data.data(), data.size());
            }catch(const std::runtime_error& error) {
                PrintConsole(string_format("failed! Cannot decode file JEDNOTKY.DEF in COMMON.FS.\n"));
                return(1);
            }

            // format convert?
            bool to_eng = convert_target == "EN" || convert_target == "ENG";
            if(!convert_target.empty())
            {
                // load UNITS.FSU
                SpellArchive *fsu = GetArchiveByName("UNITS.FSU");
                if(!fsu)
                {
                    // loading source data for add() command failed
                    PrintConsole("failed! Loading UNITS.FSU source data failed in convert() command!\n");
                    return(1);
                }
                // filter units graphics resources
                if(FilterUnitsResources(units.get(), fsu))
                {
                    PrintConsole("failed! Filtering UNITS.FSU for unknown graphic resources failed in convert() command!\n");
                    return(1);
                }
                
                // convert JEDNOTKY.DEF
                SpellUnits::Format units_format = (to_eng)?(SpellUnits::Format::ENG):(SpellUnits::Format::CZE);
                if(units->GenerateDEF(data,units_format))                    
                {
                    // failed
                    PrintConsole("failed! Conversion of JEDNOTKY.DEF to desired language format %s in COMMON.FS.\n",convert_target);
                    return(1);
                }
                // replace it
                if(arch->AddFile(data,"JEDNOTKY.DEF",true))
                {
                    PrintConsole("failed! Conversion of JEDNOTKY.DEF to desired language format %s in COMMON.FS.\n",convert_target);
                    return(1);
                }
            }

            // apply units moonwalk?
            if(units_moonwalk)
            {
                // load UNITS.FSU
                SpellArchive *fsu = GetArchiveByName("UNITS.FSU");
                if(!fsu)
                {
                    PrintConsole("failed! Loading UNITS.FSU source data failed in unitsmoonwalk() command!\n");
                    return(1);
                }
                if(UnitsMoonwalk(units.get(), fsu))
                {
                    PrintConsole("failed! unitsmoonwalk() command failed!\n");
                    return(1);
                }
            }

            // use local randomizer rules?
            UnitRandomizerSetup *rand_rules = NULL;
            if(config.randomize == RandomizerMode::LOCAL)
            {
                // make sure there are no out of range units and probabilities are ok
                rand_rules = &config.rand_rules;                
                rand_rules->Validate(units.get(),true);
            }
                       
            // for each possible map script:
            for(auto& name: arch->GetItemNames())
            {
                std::string key = "M??_*.DEF";
                if(!wildcmp(key,name))
                    continue;
                if(arch->GetFile(name,data))
                {
                    // unknown command
                    PrintConsole("failed! Unit randomizer cannot load file \"%s\" in COMMON.FS.\n",name);
                    return(1);
                }
                std::string def(data.begin(),data.end());

                // try randomize?
                if(config.randomize != RandomizerMode::OFF)
                {
                    if(UnitRandomizer::RandomizeMap(def,units.get(),rand_rules))
                    {
                        PrintConsole("failed! Unit randomizer modifying \"%s\" failed: %s\n",name,UnitRandomizer::m_last_error);
                        return(1);
                    }
                }

                // swap units?
                if(!swap_map_units_list.empty())
                {
                    if(SwapMapUnits(def,units.get(),swap_map_units_list))
                    {
                        PrintConsole("failed! Unit swap in \"%s\" failed: %s\n",name,m_last_error);
                        return(1);
                    }
                }

                // other map DEF file mods
                if(config.no_night_vission || config.check_maps)
                {
                    if(ProcMapDEFs(def,units.get(),config.no_night_vission,config.check_maps))
                    {
                        PrintConsole("failed! Modifying \"%s\" failed: %s\n",name,m_last_error);
                        return(1);
                    }
                }

                // convert video file extensions?
                if(!convert_target.empty())
                {
                    if(ConvertVideoNames(def, !to_eng))
                    {
                        PrintConsole("failed! Converting mod video names to target language %s failed in file \"%s\"\n",convert_target, name);
                        return(1);
                    }
                }                

                // finally replace file in archive
                if(arch->AddFile(def,name,true))
                {
                    PrintConsole("failed! Modifying \"%s\" failed: %s\n",name,arch->GetLastError());
                    return(1);
                }
            }

            // for each possible level script:
            for(auto& name: arch->GetItemNames())
            {
                std::string key = "LEVEL_*.DEF";
                if(!wildcmp(key,name))
                    continue;
                if(arch->GetFile(name,data))
                {
                    // unknown command
                    PrintConsole("failed! Unit map swapper cannot load file \"%s\" in COMMON.FS.\n",name);
                    return(1);
                }
                std::string def(data.begin(),data.end());                          

                // randomize?
                if(config.randomize == RandomizerMode::LOCAL)
                {
                    if(UnitRandomizer::RandomizeLevel(def,units.get(),rand_rules))
                    {
                        PrintConsole("failed! Unit randomization of \"%s\" failed: %s\n",name,UnitRandomizer::m_last_error);
                        return(1);
                    }
                }
                
                // swap units?
                if(!swap_map_units_list.empty())
                {
                    if(SwapLevelUnits(def,units.get(),swap_map_units_list))
                    {
                        PrintConsole("failed! Unit swap in \"%s\" failed: %s\n",name,m_last_error);
                        return(1);
                    }
                }

                // convert video file extensions?
                if(!convert_target.empty())
                {
                    if(ConvertVideoNames(def,!to_eng))
                    {
                        PrintConsole("failed! Converting mod video names to target language %s failed in file \"%s\"\n",convert_target,name);
                        return(1);
                    }
                }

                // replace
                if(arch->AddFile(def,name,true))
                {
                    PrintConsole("failed! Unit randomizer modifying \"%s\" failed: %s\n",name,arch->GetLastError());
                    return(1);
                }
            }


            // randomize trees?
            if(config.trees_rand)
            {
                // try load all terrains

                // make list of terrain archive (should be loaded in memory)
                std::vector<FSarchive*> terr_fs_list;
                std::vector<std::string> terr_fs_names = {"T11.FS", "PUST.FS", "DEVAST.FS"};
                for(auto& fs_name: terr_fs_names)
                {
                    auto *fs_arch = GetArchiveByName(fs_name);
                    if(!fs_arch || !fs_arch->m_fs)
                        continue;
                    terr_fs_list.push_back(fs_arch->m_fs);
                }

                // prepare randomizer rules
                SpellTreeRandomizer trees_rand;
                if(trees_rand.PrepareRules(config.trees_rand_rules, terr_fs_list))
                {
                    PrintConsole("failed! Trees randomizer failed on preparing rules: %s\n",trees_rand.m_last_error);
                    return(1);
                }

                // for each possible map DTA:
                for(auto& name: arch->GetItemNames())
                {
                    // possible map DTA files
                    std::string key = "*.DTA";
                    if(!wildcmp(key,name))
                        continue;                                      

                    // skip maps that were visited in listed save game
                    std::string map_name = name;
                    map_name = strrep(map_name,".DTA",".MAP");
                    if(iequals(config.save_map_names,map_name) >= 0)
                        continue;
                    
                    // get source DTA map
                    if(arch->GetFile(name,data))
                    {
                        PrintConsole("failed! Trees randomizer cannot load file \"%s\" in COMMON.FS.\n",name);
                        return(1);
                    }

                    // get DTA map hash
                    std::hash<std::string> hash;
                    std::string str(data.begin(),data.end());
                    auto dta_hash = hash(str);                    			                                    
                    
                    // try randomize map
                    if(trees_rand.RandomizeMapDTA(data,name))
                    {
                        PrintConsole("failed! Trees randomizer failed processing map DTA file \"%s\" in COMMON.FS: %s\n",name,trees_rand.m_last_error);
                        return(1);
                    }

                    // finally replace file in archive
                    if(arch->AddFile(data,name,true))
                    {
                        PrintConsole("failed! Trees randomizer failed modifying \"%s\": %s\n",name,arch->GetLastError());
                        return(1);
                    }

					// check if there is already metadata for this map
                    auto info_name = strrep(name, ".DTA", ".DTI");
                    std::string info;
                    if(!arch->GetFile(info_name,info))
                    {
                        // metadata exist - keep it as is
                        continue;
                    }
                    // nope, make new DTA metadata so we know that this map was modified and we can skip it in future randomization					
                    info += info_make_string("map_dta_name", name);
                    info += info_make_uint64("hash", dta_hash);
					if(arch->AddFile(info, info_name, true))
					{
						PrintConsole("failed! Trees randomizer failed writing modified map metadata \"%s\": %s\n", info_name, arch->GetLastError());
						return(1);
					}                     
                    
                } // for each common.fs file

            } // if(config.trees_rand)


            // archive pruning
            if(config.prune_archives)
            {
                // make list of terrain archive (should be loaded in memory)
                std::vector<SpellArchive*> terr_fs_list;
                std::vector<std::string> terr_fs_names = {"T11.FS", "PUST.FS", "DEVAST.FS"};
                for(auto& fs_name: terr_fs_names)
                {
                    auto* fs_arch = GetArchiveByName(fs_name);
                    if(!fs_arch || !fs_arch->m_fs)
                        continue;
                    terr_fs_list.push_back(fs_arch);
                }
                
                // for each terrain:
                for(auto &terr_fs: terr_fs_list)
                {                    
                    // mark optional stuff
                    terr_fs->m_fs->SetUsed("*");
                    terr_fs->m_fs->ClearUsed("GC??_???.DTA");
                    terr_fs->m_fs->ClearUsed("PL???_??.DTA");
                    terr_fs->m_fs->ClearUsed("DM??_???.DTA");
                    terr_fs->m_fs->ClearUsed("CP?_????.DTA");
                    terr_fs->m_fs->ClearUsed("RKA?_???.DTA");
                    terr_fs->m_fs->ClearUsed("POA?_???.DTA");
                    //terr_fs->m_fs->ClearUsed("STA_*.DTA");                                     

                    // for each possible map DTA mark used items
                    for(auto& name: arch->GetItemNames())
                    {
                        // possible map DTA files
                        std::string key = "*.DTA";
                        if(!wildcmp(key,name))
                            continue;
                        if(arch->GetFile(name,data))
                        {
                            PrintConsole("failed! Archive pruner cannot load file \"%s\" in COMMON.FS.\n",name);
                            return(1);
                        }

                        // process map
                        if(ProcMapDTAs(data,name,terr_fs))
                        {
                            PrintConsole("failed! Archive pruner failed processing map DTA file \"%s\" in COMMON.FS: %s\n",name,m_last_error);
                            return(1);
                        }
                    }

                    // remove stuff that was not found i maps
                    terr_fs->m_fs->RemoveUnused();
                }
            }


        } // randomizers/swappers and stuff for common.fs

        PrintConsole("done (%s files).\n", arch->CountStr());
    } // for each archive   

     
    // --- saving archives
    for(auto& arch_name: archive_names)
    {
        auto arch = GetArchiveByName(arch_name);
        if(!arch)
            continue;
        auto arch_path = arch->m_save_path;
        auto org_path = arch->m_orig_path;

        PrintConsole(" - Saving archive %s ... ",arch_name);

        // check archive limits
        if(!config.force_write && config.check_limits && arch->Count() >= config.ver.fs_count_limit)
        {
            // too many files
            PrintConsole("failed! Too many files (%d of %d) for detected game version.\n"
                "You may try to use 'Mod->Prune archives' build option to remove unused content or use patched Spellcross with bigger limits.\n",arch->Count(),config.ver.fs_count_limit);
            return(1);
        }
        
        // check if target archive differs from newly built one
        bool must_write = config.force_write && !arch->isEmpty();
        if(!must_write && !arch->isEmpty() && std::filesystem::exists(arch_path))
        {            
            // try load archive from target path            
            SpellArchive ref_arch;
            if(ref_arch.Load(arch_path))
            {
                // archive loading failed
                PrintConsole("failed! Loading target archive \"%s\".\n%s\n",arch_path,ref_arch.GetLastError());
                return(1);
            }
            // compare by content
            must_write |= !arch->Compare(ref_arch);            
        }
        if(!must_write && !arch->isEmpty() && std::filesystem::exists(org_path) && !std::filesystem::exists(arch_path))
        {
            // try load archive from spellcross target path
            SpellArchive ref_arch;
            if(ref_arch.Load(org_path))
            {
                // archive loading failed
                PrintConsole("failed! Loading target archive \"%s\".\n%s\n",org_path,ref_arch.GetLastError());
                return(1);
            }
            // compare by content
            must_write |= !arch->Compare(ref_arch);
        }
        if(!must_write && !arch->isEmpty() && !std::filesystem::exists(arch_path) && org_path.empty())
        {
            // force write if archive not present in-game
            must_write =  true;
        }
        if(!must_write)
        {
            //PrintConsole("done at \"%ls\" (no change).\n",arch_path.wstring().c_str());
            PrintConsole("done (not saving: no change detected).\n");
            continue;
        }
        if(arch->isEmpty())
        {
            PrintConsole("done (not saving: empty archive).\n");
            continue;
        }

        // try save archive
        if(arch->Save(arch_path, true))
        {
            // writting archive failed
            PrintConsole("failed! Saving target archive \"%s\".\n%s\n",arch_path,arch->GetLastError());
            return(1);
        }

        PrintConsole("%s files saved to \"%s\".\n",arch->CountStr(),arch_path);
    
    } // for each archive

    PrintConsole(" - Building mod done!\n");

    return(0);
}

// checks if there is something to restore (silent - no console output)
int SpellMod::CheckRestoreMod(Config& config, bool &something_to_restore)
{
    something_to_restore = false;

    // try load state ini
    CSimpleIniA ini;
    ini.SetUnicode(true);
    if(ini.LoadFile(config.state_ini_path.wstring().c_str()) != SI_OK)
    {
        return(0); // nothing to restore
    }
    
    // scan archives list
    std::list<CSimpleIniA::Entry> arch_list;
    ini.GetAllSections(arch_list);
    bool was_error = false;
    for(auto& arch: arch_list)
    {
        std::string name = arch.pItem;
        auto modified = ini.GetBoolValue(name.c_str(),"modified",false);        
        if(modified)
        {
            something_to_restore = true;
            return(0);
        }
    }
    return(0);
}

// try restore files state based on state ini
int SpellMod::RestoreMod(Config& config)
{
    PrintConsole("Restoring game archives ... ");

    bool something_to_restore;
    CheckRestoreMod(config, something_to_restore);
    if(!something_to_restore)
    {
        PrintConsole("done (nothing to do)!\n");
        return(0); // nothing to restore
    }

    CSimpleIniA ini;
    ini.SetUnicode(true);
    if(ini.LoadFile(config.state_ini_path.wstring().c_str()) != SI_OK)
    {
        PrintConsole("done (nothing to do)!\n");
        return(0); // nothing to restore
    }
    
    PrintConsole("\n - loading state file (%s)\n",config.state_ini_path);
    std::list<CSimpleIniA::Entry> arch_list;
    ini.GetAllSections(arch_list);        
    bool was_error = false;
    for(auto& arch: arch_list)
    {
        std::string name = arch.pItem;

        // is this save game folder?
        bool is_save = name == "SAVE";

        PrintConsole(" - restoring %s ... ", name.c_str());

        auto modified = ini.GetBoolValue(name.c_str(), "modified", false);
        auto location_cstr = ini.GetValue(name.c_str(), "location", NULL);
        auto where_original_cstr = ini.GetValue(name.c_str(),"where_original",NULL);
        auto mod_from_cstr = ini.GetValue(name.c_str(),"mod_from",NULL);
        if(!modified)
        {         
            ini.Delete(name.c_str(),NULL);
            PrintConsole("done\n",name.c_str());
            continue;
        }
        if(!location_cstr || !where_original_cstr || !mod_from_cstr)
        {            
            PrintConsole("failed! Missing some of original/mod/location path values.\n");
            was_error = true;
            continue;
        }
        auto location = std::filesystem::path(location_cstr);
        auto where_original = std::filesystem::path(where_original_cstr);
        auto mod_from = std::filesystem::path(mod_from_cstr);
        bool has_original = !where_original.empty();

        if(!mod_from.empty())
        {
            if(!std::filesystem::exists(mod_from.parent_path()))
            {
                PrintConsole("failed! Mod MAKE directory not exist (%s).\n",mod_from.parent_path());
                was_error = true;
                continue;
            }
            if(!std::filesystem::exists(location))
            {
                PrintConsole("failed! Game archive path not exist (%s).\n",location);
                was_error = true;
                continue;
            }

            // move mod file back to MAKE location
            if(fs_rename(location,mod_from))
            {
                PrintConsole("failed! Moving mod (%s) back to MAKE location (%s).\n",location,mod_from);
                was_error = true;
                continue;
            }            
            if(is_save)
                MakeSaveIni(mod_from,string_format("Save games of mod \"%s\"",config.mod_path));
        }       
                
        if(has_original && !std::filesystem::exists(where_original))
        {
            PrintConsole("failed! Original game archive path not exist (%s).\n",where_original);
            was_error = true;
            continue;
        }
                
        // move original from temp back to game location
        if(has_original && fs_rename(where_original,location))
        {
            PrintConsole("failed! Moving original from temp location (%s) back (%s).\n",where_original,location);
            was_error = true;
            continue;
        }
        if(is_save)
            MakeSaveIni(location,"Original game SAVE folder");

        PrintConsole("done.\n");
        ini.Delete(name.c_str(),NULL);
    }

    if(ini.SaveFile(config.state_ini_path.wstring().c_str()) != SI_OK)
    {
        PrintConsole(" - Saving mod state ini failed!\n");
        return(1);
    }
    if(was_error)
        PrintConsole(" - Restoration done with errors!\n");
    else
        PrintConsole(" - Restoration done!\n");
    return(0);
}

// swap mod file to game
int SpellMod::SwapMod(Config& config, bool allow_restore)
{
    auto mod_dir = config.mod_path.parent_path();

    // first check if there is unrestored stuff and restore it
    bool something_to_restore;
    CheckRestoreMod(config,something_to_restore);
    if(something_to_restore && !allow_restore)
    {
        PrintConsole("Modifying game archives ... failed! There is unrestored mod. Restore mod first.\n");
        return(1);
    }
    if(something_to_restore)
    {
        int err = RestoreMod(config);
        if(err)
            return(err);
    }

    PrintConsole("Modifying game archives ... \n");

    // dow basic parse of mod DEF file
    if(LoadDEF(config))
    {        
        return(1);
    }

    // check MAKE folder
    auto path = GetPath("MAKE");
    if(!path->isValid())
        return(1);
    auto make_dir = path->path;

    // candidate search paths of original Spellcross archives
    /*std::vector<std::filesystem::path> spell_dirs = {config.spell_dir};
    if(config.allow_cd_mod && !config.spellcd_dir.empty())
        spell_dirs.push_back(config.spellcd_dir);      */

    // look for all archives in mod MAKE
    PrintConsole(" - Reading MAKE folder archives...\n");
    std::vector<ModArchivesList> arch_list;
    std::vector<std::filesystem::path> dir_list;
    for(const auto& entry: std::filesystem::directory_iterator(make_dir))
    {
        auto item = entry.path();
        if(entry.is_directory())
            continue;
        auto name = item.filename().string();
        name = toupper(name);
        if(!wildcmp("*.FS*",name.c_str()))
            continue;        

        ModArchivesList arch;
        arch.name = name;
        arch.source = item;

        // try to find where to place it original spellcross data (can be installation or CD)
        arch.dest = config.spell_dir / "DATA" / name;
        auto cd_dest = config.spellcd_dir / "DATA" / name;
        if(!config.spellcd_dir.empty() && config.allow_cd_mod && std::filesystem::exists(cd_dest))
            arch.dest = cd_dest;        
        /*if(arch.dest.empty())
        {            
            continue;
            //return(1);
        }*/

        arch.dest_dir = arch.dest.parent_path();
        dir_list.push_back(arch.dest_dir);
        arch_list.push_back(arch);
    }

    // make temp directory where original spellcross data will be stored
    auto temp_dir_name = "spellcross_mod_builder_orig_data_temp";
    
    // make temp directories
    std::sort(dir_list.begin(),dir_list.end());
    auto dir_list_un = std::unique(dir_list.begin(), dir_list.end());
    dir_list.resize(std::distance(dir_list.begin(),dir_list_un));
    for(auto dir: dir_list)
    {
        dir.append(temp_dir_name);
        std::filesystem::create_directories(dir);
    }

    CSimpleIniA ini;
    //ini.LoadFile(config.state_ini_path.wstring().c_str());
    
    // swap archives
    bool was_error = false;
    for(auto &arch: arch_list)
    {
        auto temp_path = arch.dest_dir / temp_dir_name / arch.name;
        bool has_orig = std::filesystem::exists(arch.dest);

        PrintConsole(" - Replacing archive %s ... ", arch.name.c_str());
        
        // move original to temp
        if(has_orig && fs_rename(arch.dest,temp_path))
        {
            PrintConsole("failed! Moving original (%s) to temp location (%s).\n",arch.dest,temp_path);
            was_error = true;
            break;
        }
        ini.SetBoolValue(arch.name.c_str(),"modified",true);
        ini.SetValue(arch.name.c_str(),"location",arch.dest.string().c_str());
        if(has_orig)
            ini.SetValue(arch.name.c_str(),"where_original",temp_path.string().c_str());
        else
            ini.SetValue(arch.name.c_str(),"where_original","");
        ini.SetValue(arch.name.c_str(),"mod_from","");

        // move mod to original
        if(fs_rename(arch.source,arch.dest))
        {
            PrintConsole("failed! Moving mod (%s) to game location (%s).\n",arch.source,arch.dest);
            was_error = true;
            break;
        }
        ini.SetValue(arch.name.c_str(),"mod_from",arch.source.string().c_str());
                
        PrintConsole("done.\n");
    }
    
    // swap save games?
    if(!was_error && config.move_saves)
    {        
        auto save_dir = config.spell_dir / "SAVE";
        auto mod_save_dir = mod_dir / "save";
        auto save_temp_dir = config.spell_dir / "spellcross_mod_builder_orig_save_temp";

        // try make save directories if not exist
        if(!std::filesystem::exists(save_dir))
            std::filesystem::create_directory(save_dir);
        std::vector<std::filesystem::path> save_dirs;
        for(int k = 0; k <= 8; k++)
            save_dirs.push_back(save_dir / string_format("SAVE%04d",k));
        save_dirs.push_back(save_dir / "WORKDIR");
        for(auto& dir: save_dirs)
            if(!std::filesystem::exists(dir))
                std::filesystem::create_directory(dir);
                
        PrintConsole(" - Replacing SAVE games ...");
        if(!std::filesystem::exists(mod_save_dir))
        {
            // no save games in mod folder yet: make a copy of current game saves
            if(fs_copy(save_dir,mod_save_dir,std::filesystem::copy_options::recursive))
            {
                PrintConsole("failed! Making initial copy of games saves (%s) to mod location (%s).\n",save_dir,mod_save_dir);
                was_error = true;
            }
            else
                MakeSaveIni(mod_save_dir,"Initial copy of original Spellcross SAVE folder");
        }
                
        
        // now try to swap saves
        if(!was_error && fs_rename(save_dir,save_temp_dir))
        {
            PrintConsole("failed! Moving original saves (%s) to temp location (%s).\n",save_dir,save_temp_dir);
            was_error = true;
        }
        else if(!was_error)
        {
            MakeSaveIni(save_temp_dir,"Temporary copy of original game SAVE folder");

            ini.SetBoolValue("SAVE","modified",true);
            ini.SetValue("SAVE","location",save_dir.string().c_str());
            ini.SetValue("SAVE","where_original",save_temp_dir.string().c_str());
            ini.SetValue("SAVE","mod_from","");     

            MakeSaveIni(mod_save_dir,string_format("Save games of mod \"%s\"",config.mod_path));
                        
            if(fs_rename(mod_save_dir,save_dir))
            {
                PrintConsole("failed! Moving mod saves (%s) to game location (%s).\n",mod_save_dir,save_dir);
                was_error = true;
            }
            else
            {
                ini.SetValue("SAVE","mod_from",mod_save_dir.string().c_str());            
            }
        }

        if(!was_error)
            PrintConsole(" done\n");
        
    }

    // save state
    ini.SaveFile(config.state_ini_path.wstring().c_str());
    if(was_error)
        PrintConsole(" - Game modification failed!\n");
    else
        PrintConsole(" - Game mod done!\n");

    return(was_error);
}

// cleanup mod state file
int SpellMod::CleanupMod(Config& config)
{
    PrintConsole("Cleaun up mod state file ... ");
    
    CSimpleIniA ini;
    ini.SetUnicode(true);
    if(ini.LoadFile(config.state_ini_path.wstring().c_str()) != SI_OK)
    {
        PrintConsole("done (no state file found)!\n");
        return(0); // nothing to restore
    }

    ini.Reset();
    ini.SaveFile(config.state_ini_path.wstring().c_str());

    PrintConsole("done!\n");
        
    return(0);
}


// write save.ini to given folder
int SpellMod::MakeSaveIni(std::filesystem::path save_dir, std::string description)
{
    CSimpleIniA save_ini;
    save_ini.SetValue("SAVE","what_is_it","Set of Spellcross save games (SAVE folder) moved/copied by Spellcross Mod Builder","; Info");
    save_ini.SetValue("SAVE","description",description.c_str(),"; Save games set description");
    save_ini.SetValue("SAVE","date",get_local_time_str().c_str(),"; Timestamp of last move of this saves set");
    auto save_ini_path = save_dir / "save.ini";
    return(save_ini.SaveFile(save_ini_path.wstring().c_str()));
}

// read save.ini in save folder
int SpellMod::GetSaveIni(std::filesystem::path save_dir,SaveInfo& info)
{    
    info.description = "";
    info.time = "";

    auto save_ini_path = save_dir / "save.ini";
    if(save_ini_path.empty())
        return(1);
    CSimpleIniA save_ini;
    save_ini.LoadFile(save_ini_path.wstring().c_str());

    auto desc = save_ini.GetValue("SAVE","description");
    if(desc)
        info.description = desc;

    auto date = save_ini.GetValue("SAVE","date");
    if(date)
        info.time = date;

    return(0);
}

// make ini with mod options values
int SpellMod::MakeOptionsIni(std::filesystem::path ini_path,std::vector<SpellModOption>& options)
{    
    CSimpleIniA ini;
    for(auto &opt: options)
        ini.SetLongValue("OPTIONS",opt.label.c_str(),opt.value,string_format("; %s",opt.description.c_str()).c_str());
    return(ini.SaveFile(ini_path.wstring().c_str()));
}

// load option values from ini (if exist)
int SpellMod::LoadOptionsIni(std::filesystem::path ini_path,std::vector<SpellModOption>& options)
{
    CSimpleIniA ini;
    ini.LoadFile(ini_path.wstring().c_str());
    CSimpleIniA save_ini;
    for(auto& opt: options)
        opt.value = ini.GetLongValue("OPTIONS",opt.label.c_str(),opt.value);        
    return(0);
}



