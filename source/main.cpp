//=============================================================================
// Spellcross Mod Launcher
// ----------------------------------------------------------------------------
// Top level functions, wxWidgets GUI.
// 
// This code is part of Spellcross Mod Launcher project.
// (c) 2026, Stanislav Maslan, s.maslan@seznam.cz
// url: https://github.com/smaslan/Spellcross-Mod-Launcher
// Distributed under MIT license, https://opensource.org/licenses/MIT.
//=============================================================================
// 
// For compilers that support precompilation, includes "wx/wx.h".
//#define wxMSVC_VERSION_ABI_COMPAT
#include <wx/wxprec.h>
//#include <wx/msw/wx.rc>
#ifndef WX_PRECOMP
#include <wx/wx.h>
#endif

/*#pragma comment(linker,"\"/manifestdependency:type='win32' \
name='Microsoft.Windows.Common-Controls' version='6.0.0.0' \
processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")*/

#include <wx/timer.h>
#include <wx/filedlg.h>
#include <wx/stdpaths.h>
#include <wx/timer.h>
#include <wx/volume.h>

#include <filesystem>
#include <string>
#include <set>

#include "other.h"
#include "log.h"
#include "wx_other.h"
#include "simpleini.h"
#include "spell_install.h"
#include "spell_randomizer.h"
#include "SpellMod.h"
#include "SpellLaunch.h"
#include "SpellSaves.h"

#include "forms/form_about.h"
#include "forms/form_edit.h"
#include "forms/form_save_backup.h"
#include "forms/form_save_edit.h"
#include "forms/form_units_rand.h"
#include "forms/form_trees_rand.h"
#include "forms/form_dialog.h"
#include "forms/form_save_check.h"
#include "forms/form_patch.h"

#include "main.h"


wxIMPLEMENT_APP(MyApp);
bool MyApp::OnInit()
{		
	// for saving PNG file (among other stuff)
    wxInitAllImageHandlers();
	
    // load config.ini
    //ini.SetUnicode();
    ini.LoadFile("config.ini");

	// logger?
	bool log_state = ini.GetBoolValue("SETUP","enable_log_file",false);
	LogFile::SetPath(GetExecutableDir() / "log.txt");
	LogFile::SetState(log_state);
	if(log_state)
		LogFile::ClearLog();
	LogFile::Write("App start at %s\n",get_local_time_str().c_str());

    // default window size
    int win_x_size = ini.GetLongValue("STATE","win_x_size",900);
    int win_y_size = ini.GetLongValue("STATE","win_y_size",750);
    bool win_maximize = ini.GetBoolValue("STATE","win_maximize",false);

    // limit to screen size
    int disp_x_size;
    int disp_y_size;
    wxDisplaySize(&disp_x_size,&disp_y_size);
    win_x_size = std::min(win_x_size,disp_x_size);
    win_y_size = std::min(win_y_size,disp_y_size);

    // --- run main form    
    // main window frame
    FormMain* frame = new FormMain(NULL,&ini);
    frame->SetSize(win_x_size,win_y_size);
    if(win_maximize)
        frame->Maximize();

    // set icon
    wxIcon appIcon;
    appIcon.LoadFile("IDI_ICON2",wxBITMAP_TYPE_ICO_RESOURCE);
    if(appIcon.IsOk())
        frame->SetIcon(appIcon);

    frame->Center();
    // show main frame
    frame->Show(true);
    return(true);
}

// exit app
int MyApp::OnExit()
{
    // save INI
    ini.SaveFile("config.ini");

    return(0);
}



FormMain::FormMain(wxWindow* parent,CSimpleIniA* ini,wxWindowID id,const wxString& title,const wxPoint& pos,const wxSize& size,long style) : wxFrame(parent,id,title,pos,size,style)
{
	// <wxFormsBuilder> - Section auto-inserted from 'forms.cpp' class 'FormMain' on 2026-10-28 09:01:06
	this->SetSizeHints( wxSize( 900,650 ), wxDefaultSize );
	this->SetForegroundColour( wxSystemSettings::GetColour( wxSYS_COLOUR_WINDOWTEXT ) );
	this->SetBackgroundColour( wxSystemSettings::GetColour( wxSYS_COLOUR_MENU ) );
	
	mMenu = new wxMenuBar( 0 );
	mmFile = new wxMenu();
	wxMenuItem* mmModPath;
	mmModPath = new wxMenuItem( mmFile, wxID_MM_MOD_PATH, wxString( _("Select mod") ) + wxT('\t') + wxT("Ctrl+O"), wxEmptyString, wxITEM_NORMAL );
	mmFile->Append( mmModPath );
	
	mmFile->AppendSeparator();
	
	wxMenuItem* mmSpellPath;
	mmSpellPath = new wxMenuItem( mmFile, wxID_MM_SPELL_PATH, wxString( _("Set spellcross path") ) , wxEmptyString, wxITEM_NORMAL );
	mmFile->Append( mmSpellPath );
	
	wxMenuItem* mmSpellcdPath;
	mmSpellcdPath = new wxMenuItem( mmFile, wxID_MM_SPELLCD_PATH, wxString( _("Set Spellcross CD path") ) , wxEmptyString, wxITEM_NORMAL );
	mmFile->Append( mmSpellcdPath );
	
	mmFile->AppendSeparator();
	
	wxMenuItem* mmDosboxPath;
	mmDosboxPath = new wxMenuItem( mmFile, wxID_MM_DOSBOX_PATH, wxString( _("Set DOSbox path") ) , wxEmptyString, wxITEM_NORMAL );
	mmFile->Append( mmDosboxPath );
	
	mmFile->AppendSeparator();
	
	wxMenuItem* mmExit;
	mmExit = new wxMenuItem( mmFile, wxID_MM_EXIT, wxString( _("Exit") ) + wxT('\t') + wxT("Alt+F4"), wxEmptyString, wxITEM_NORMAL );
	mmFile->Append( mmExit );
	
	mMenu->Append( mmFile, _("File") );
	
	mmSetup = new wxMenu();
	wxMenuItem* mmInstall;
	mmInstall = new wxMenuItem( mmSetup, wxID_MM_INSTALL, wxString( _("Install game") ) , wxEmptyString, wxITEM_NORMAL );
	mmSetup->Append( mmInstall );
	
	mmSetup->AppendSeparator();
	
	wxMenuItem* mmPatch;
	mmPatch = new wxMenuItem( mmSetup, wxID_MM_PATCH, wxString( _("Apply patch to SPELCROS.EXE") ) , wxEmptyString, wxITEM_NORMAL );
	mmSetup->Append( mmPatch );
	
	wxMenuItem* mmPatchInfo;
	mmPatchInfo = new wxMenuItem( mmSetup, wxID_MM_PATCH_INFO, wxString( _("Patch read me") ) , wxEmptyString, wxITEM_NORMAL );
	mmSetup->Append( mmPatchInfo );
	
	mmSetup->AppendSeparator();
	
	wxMenuItem* mmEditSpellCfg;
	mmEditSpellCfg = new wxMenuItem( mmSetup, wxID_MM_EDIT_SPELLCFG, wxString( _("Edit SPELCROS.CFG") ) , wxEmptyString, wxITEM_NORMAL );
	mmSetup->Append( mmEditSpellCfg );
	
	wxMenuItem* mmEditDOSboxCfg;
	mmEditDOSboxCfg = new wxMenuItem( mmSetup, wxID_MM_EDIT_DOSBOX_CFG, wxString( _("Edit DOSbox config file") ) , wxEmptyString, wxITEM_NORMAL );
	mmSetup->Append( mmEditDOSboxCfg );
	
	mmSetup->AppendSeparator();
	
	wxMenuItem* mmRunSetupBat;
	mmRunSetupBat = new wxMenuItem( mmSetup, wxID_MM_RUN_SETUPBAT, wxString( _("Run game SETUP.BAT (sound)") ) , wxEmptyString, wxITEM_NORMAL );
	mmSetup->Append( mmRunSetupBat );
	
	mMenu->Append( mmSetup, _("Setup") );
	
	mmMod = new wxMenu();
	wxMenuItem* mmModInfo;
	mmModInfo = new wxMenuItem( mmMod, wxID_MM_MOD_INFO, wxString( _("Show mod info") ) + wxT('\t') + wxT("Ctrl+I"), wxEmptyString, wxITEM_NORMAL );
	mmMod->Append( mmModInfo );
	
	mmMod->AppendSeparator();
	
	wxMenuItem* mmModBuild;
	mmModBuild = new wxMenuItem( mmMod, wxID_MM_MOD_BUILD, wxString( _("Build mod") ) + wxT('\t') + wxT("F2"), wxEmptyString, wxITEM_NORMAL );
	mmMod->Append( mmModBuild );
	
	wxMenuItem* mmModBuildForce;
	mmModBuildForce = new wxMenuItem( mmMod, wxID_MM_MOD_BUILD_FORCE, wxString( _("Force rebuild mod") ) + wxT('\t') + wxT("Ctrl+F2"), wxEmptyString, wxITEM_NORMAL );
	mmMod->Append( mmModBuildForce );
	
	wxMenuItem* mmModBuildNoCheck;
	mmModBuildNoCheck = new wxMenuItem( mmMod, wxID_MM_MOD_BUILD_NO_CHECK, wxString( _("Build ignoring checks and no pruning") ) + wxT('\t') + wxT("Alt+F2"), wxEmptyString, wxITEM_NORMAL );
	mmMod->Append( mmModBuildNoCheck );
	
	wxMenuItem* mmModBuildSwap;
	mmModBuildSwap = new wxMenuItem( mmMod, wxID_MM_MOD_BUILD_SWAP, wxString( _("Build and swap") ) + wxT('\t') + wxT("Shift+F2"), wxEmptyString, wxITEM_NORMAL );
	mmMod->Append( mmModBuildSwap );
	
	wxMenuItem* mmModRestore;
	mmModRestore = new wxMenuItem( mmMod, wxID_MM_MOD_RESTORE, wxString( _("Restore original") ) + wxT('\t') + wxT("F3"), wxEmptyString, wxITEM_NORMAL );
	mmMod->Append( mmModRestore );
	
	wxMenuItem* mmModCleanup;
	mmModCleanup = new wxMenuItem( mmMod, wxID_MM_MOD_CLEAN, wxString( _("Cleanup mod config") ) , wxEmptyString, wxITEM_NORMAL );
	mmMod->Append( mmModCleanup );
	
	mmMod->AppendSeparator();
	
	mmModOptCheckLimits = new wxMenuItem( mmMod, wxID_MM_MOD_OPT_CHECK_ARCH, wxString( _("Check archive limits") ) , _("Check selected game EXE version archive size limits on build/run."), wxITEM_CHECK );
	mmMod->Append( mmModOptCheckLimits );
	mmModOptCheckLimits->Check( true );
	
	mmModOptPruneArch = new wxMenuItem( mmMod, wxID_MM_MOD_OPT_PRUNE_ARCH, wxString( _("Prune archives") ) , _("Tries to remove FS archives content that is not used to fit selected game engine limits."), wxITEM_CHECK );
	mmMod->Append( mmModOptPruneArch );
	
	mmMod->AppendSeparator();
	
	wxMenuItem* mmEditModDEF;
	mmEditModDEF = new wxMenuItem( mmMod, wxID_MM_EDIT_MOD_DEF, wxString( _("Edit mod DEF file") ) , wxEmptyString, wxITEM_NORMAL );
	mmMod->Append( mmEditModDEF );
	
	wxMenuItem* mmCfgRandomizer;
	mmCfgRandomizer = new wxMenuItem( mmMod, wxID_MM_CFG_RANDOMIZER, wxString( _("Config units randomizer") ) , wxEmptyString, wxITEM_NORMAL );
	mmMod->Append( mmCfgRandomizer );
	
	wxMenuItem* mmCfgTreesRand;
	mmCfgTreesRand = new wxMenuItem( mmMod, wxID_MM_CFG_TREES_RAND, wxString( _("Config trees randomizer") ) , wxEmptyString, wxITEM_NORMAL );
	mmMod->Append( mmCfgTreesRand );
	
	mMenu->Append( mmMod, _("Mod") );
	
	mmSave = new wxMenu();
	msmSaveOrig = new wxMenu();
	wxMenuItem* msmSaveOrigItem = new wxMenuItem( mmSave, wxID_ANY, _("Original game saves"), wxEmptyString, wxITEM_NORMAL, msmSaveOrig );
	wxMenuItem* mmSaveWDorg;
	mmSaveWDorg = new wxMenuItem( msmSaveOrig, wxID_MM_SAVE_WD_ORG, wxString( _("Backup WORKDIR") ) , wxEmptyString, wxITEM_NORMAL );
	msmSaveOrig->Append( mmSaveWDorg );
	
	wxMenuItem* mmRestoreWDorg;
	mmRestoreWDorg = new wxMenuItem( msmSaveOrig, wxID_MM_RESTORE_WD_ORG, wxString( _("Restore WORKDIR") ) , wxEmptyString, wxITEM_NORMAL );
	msmSaveOrig->Append( mmRestoreWDorg );
	
	msmSaveOrig->AppendSeparator();
	
	wxMenuItem* mmSaveCheckOrig;
	mmSaveCheckOrig = new wxMenuItem( msmSaveOrig, wxID_MM_SAVE_CHECK_ORIG, wxString( _("Check saves consistency") ) , wxEmptyString, wxITEM_NORMAL );
	msmSaveOrig->Append( mmSaveCheckOrig );
	
	wxMenuItem* mmSaveOrig;
	mmSaveOrig = new wxMenuItem( msmSaveOrig, wxID_MM_SAVE_ORIG, wxString( _("Manage SAVEs") ) , wxEmptyString, wxITEM_NORMAL );
	msmSaveOrig->Append( mmSaveOrig );
	
	wxMenuItem* mmSaveEditOrig;
	mmSaveEditOrig = new wxMenuItem( msmSaveOrig, wxID_MM_SAVE_EDIT_ORIG, wxString( _("Savegame editor") ) , wxEmptyString, wxITEM_NORMAL );
	msmSaveOrig->Append( mmSaveEditOrig );
	
	mmSave->Append( msmSaveOrigItem );
	
	msmSaveMod = new wxMenu();
	wxMenuItem* msmSaveModItem = new wxMenuItem( mmSave, wxID_ANY, _("Mod save games"), wxEmptyString, wxITEM_NORMAL, msmSaveMod );
	wxMenuItem* mmSaveWDmod;
	mmSaveWDmod = new wxMenuItem( msmSaveMod, wxID_MM_SAVE_WD_MOD, wxString( _("Backup WORKDIR") ) , wxEmptyString, wxITEM_NORMAL );
	msmSaveMod->Append( mmSaveWDmod );
	
	wxMenuItem* mmRestoreWDmod;
	mmRestoreWDmod = new wxMenuItem( msmSaveMod, wxID_MM_RESTORE_WD_MOD, wxString( _("Restore WORKDIR") ) , wxEmptyString, wxITEM_NORMAL );
	msmSaveMod->Append( mmRestoreWDmod );
	
	msmSaveMod->AppendSeparator();
	
	wxMenuItem* mmSaveCheckMod;
	mmSaveCheckMod = new wxMenuItem( msmSaveMod, wxID_MM_SAVE_CHECK_MOD, wxString( _("Check saves consistency") ) , wxEmptyString, wxITEM_NORMAL );
	msmSaveMod->Append( mmSaveCheckMod );
	
	wxMenuItem* mmSaveMod;
	mmSaveMod = new wxMenuItem( msmSaveMod, wxID_MM_SAVE_MOD, wxString( _("Manage SAVEs") ) , wxEmptyString, wxITEM_NORMAL );
	msmSaveMod->Append( mmSaveMod );
	
	wxMenuItem* mmSaveEditMod;
	mmSaveEditMod = new wxMenuItem( msmSaveMod, wxID_MM_SAVE_EDIT_MOD, wxString( _("Savegame editor") ) , wxEmptyString, wxITEM_NORMAL );
	msmSaveMod->Append( mmSaveEditMod );
	
	mmSave->Append( msmSaveModItem );
	
	wxMenuItem* mmAutoCheckSave;
	mmAutoCheckSave = new wxMenuItem( mmSave, wxID_MM_AUTO_CHECK_SAVE, wxString( _("Auto check saves consistency") ) , _("Enable auto checking of save games consistency with COMMON.FS and selected game EXE version."), wxITEM_CHECK );
	mmSave->Append( mmAutoCheckSave );
	
	mMenu->Append( mmSave, _("Savegame") );
	
	mmRun = new wxMenu();
	wxMenuItem* mmBuildLaunch;
	mmBuildLaunch = new wxMenuItem( mmRun, wxID_MM_BUILD_LAUNCH, wxString( _("Build launch files") ) , wxEmptyString, wxITEM_NORMAL );
	mmRun->Append( mmBuildLaunch );
	
	mmRun->AppendSeparator();
	
	wxMenuItem* mmRunOrig;
	mmRunOrig = new wxMenuItem( mmRun, wxID_MM_RUN_ORIG, wxString( _("Run original") ) + wxT('\t') + wxT("F5"), wxEmptyString, wxITEM_NORMAL );
	mmRun->Append( mmRunOrig );
	
	wxMenuItem* mmRunMod;
	mmRunMod = new wxMenuItem( mmRun, wxID_MM_RUN_MOD, wxString( _("Run mod") ) + wxT('\t') + wxT("F7"), wxEmptyString, wxITEM_NORMAL );
	mmRun->Append( mmRunMod );
	
	mMenu->Append( mmRun, _("Run") );
	
	mmHelpMenu = new wxMenu();
	wxMenuItem* mmHelp;
	mmHelp = new wxMenuItem( mmHelpMenu, wxID_MM_HELP, wxString( _("Help") ) + wxT('\t') + wxT("F1"), wxEmptyString, wxITEM_NORMAL );
	mmHelpMenu->Append( mmHelp );
	
	wxMenuItem* mmAbout;
	mmAbout = new wxMenuItem( mmHelpMenu, wxID_MM_ABOUT, wxString( _("About") ) , wxEmptyString, wxITEM_NORMAL );
	mmHelpMenu->Append( mmAbout );
	
	mMenu->Append( mmHelpMenu, _("Help") );
	
	this->SetMenuBar( mMenu );
	
	sbar = this->CreateStatusBar( 1, wxSTB_SIZEGRIP, wxID_SBAR );
	wxBoxSizer* bSizer114;
	bSizer114 = new wxBoxSizer( wxVERTICAL );
	
	wxBoxSizer* bSizer16;
	bSizer16 = new wxBoxSizer( wxHORIZONTAL );
	
	wxBoxSizer* bSizer17;
	bSizer17 = new wxBoxSizer( wxVERTICAL );
	
	m_staticText115 = new wxStaticText( this, wxID_ANY, _("Spellcross installation folder:"), wxDefaultPosition, wxDefaultSize, 0 );
	m_staticText115->Wrap( -1 );
	bSizer17->Add( m_staticText115, 0, wxTOP|wxRIGHT|wxLEFT, 5 );
	
	wxBoxSizer* bSizer211;
	bSizer211 = new wxBoxSizer( wxHORIZONTAL );
	
	wxArrayString chSpellPathChoices;
	chSpellPath = new wxChoice( this, wxID_CH_SPELL_PATH, wxDefaultPosition, wxDefaultSize, chSpellPathChoices, 0 );
	chSpellPath->SetSelection( 0 );
	bSizer211->Add( chSpellPath, 1, wxEXPAND|wxBOTTOM|wxRIGHT|wxLEFT, 5 );
	
	btnSpellPath = new wxBitmapButton( this, wxID_BTN_SPELL_PATH, wxNullBitmap, wxDefaultPosition, wxDefaultSize, wxBU_AUTODRAW|wxBORDER_NONE );
	bSizer211->Add( btnSpellPath, 0, wxRIGHT, 5 );
	
	
	bSizer17->Add( bSizer211, 1, wxEXPAND, 5 );
	
	
	bSizer16->Add( bSizer17, 1, wxEXPAND, 5 );
	
	wxBoxSizer* bSizer171;
	bSizer171 = new wxBoxSizer( wxVERTICAL );
	
	bSizer171->SetMinSize( wxSize( 200,-1 ) );
	m_staticText1151 = new wxStaticText( this, wxID_ANY, _("Spellcross executable:"), wxDefaultPosition, wxDefaultSize, 0 );
	m_staticText1151->Wrap( -1 );
	bSizer171->Add( m_staticText1151, 0, wxTOP|wxRIGHT|wxLEFT, 5 );
	
	wxArrayString chSpellExecChoices;
	chSpellExec = new wxChoice( this, wxID_CH_SPELL_EXE, wxDefaultPosition, wxDefaultSize, chSpellExecChoices, 0 );
	chSpellExec->SetSelection( 0 );
	bSizer171->Add( chSpellExec, 0, wxEXPAND|wxBOTTOM|wxRIGHT|wxLEFT, 5 );
	
	
	bSizer16->Add( bSizer171, 0, wxEXPAND, 5 );
	
	
	bSizer114->Add( bSizer16, 0, wxEXPAND, 5 );
	
	wxBoxSizer* bSizer115;
	bSizer115 = new wxBoxSizer( wxHORIZONTAL );
	
	wxBoxSizer* bSizer116;
	bSizer116 = new wxBoxSizer( wxVERTICAL );
	
	m_staticText116 = new wxStaticText( this, wxID_ANY, _("Spellcross CD path (if available):"), wxDefaultPosition, wxDefaultSize, 0 );
	m_staticText116->Wrap( -1 );
	bSizer116->Add( m_staticText116, 0, wxRIGHT|wxLEFT, 5 );
	
	wxBoxSizer* bSizer221;
	bSizer221 = new wxBoxSizer( wxHORIZONTAL );
	
	wxArrayString chSpellCdPathChoices;
	chSpellCdPath = new wxChoice( this, wxID_CH_SPELLCD_PATH, wxDefaultPosition, wxDefaultSize, chSpellCdPathChoices, 0 );
	chSpellCdPath->SetSelection( 0 );
	bSizer221->Add( chSpellCdPath, 1, wxEXPAND|wxBOTTOM|wxRIGHT|wxLEFT, 5 );
	
	btnSpellcdPath = new wxBitmapButton( this, wxID_BTN_SPELLCD_PATH, wxNullBitmap, wxDefaultPosition, wxDefaultSize, wxBU_AUTODRAW|wxBORDER_NONE );
	bSizer221->Add( btnSpellcdPath, 0, wxRIGHT, 5 );
	
	
	bSizer116->Add( bSizer221, 1, wxEXPAND, 5 );
	
	
	bSizer115->Add( bSizer116, 1, wxEXPAND, 5 );
	
	wxBoxSizer* bSizer117;
	bSizer117 = new wxBoxSizer( wxVERTICAL );
	
	bSizer117->SetMinSize( wxSize( 200,-1 ) );
	m_staticText117 = new wxStaticText( this, wxID_ANY, _("Virtual CD letter:"), wxDefaultPosition, wxDefaultSize, 0 );
	m_staticText117->Wrap( -1 );
	bSizer117->Add( m_staticText117, 0, wxRIGHT|wxLEFT, 5 );
	
	wxArrayString chVirtCDChoices;
	chVirtCD = new wxChoice( this, wxID_CH_CD_LETTER, wxDefaultPosition, wxSize( -1,-1 ), chVirtCDChoices, 0 );
	chVirtCD->SetSelection( 0 );
	bSizer117->Add( chVirtCD, 0, wxBOTTOM|wxRIGHT|wxLEFT|wxEXPAND, 5 );
	
	
	bSizer115->Add( bSizer117, 0, wxEXPAND, 5 );
	
	wxBoxSizer* bSizer78;
	bSizer78 = new wxBoxSizer( wxVERTICAL );
	
	
	bSizer115->Add( bSizer78, 1, wxEXPAND, 5 );
	
	
	bSizer114->Add( bSizer115, 0, wxEXPAND, 5 );
	
	wxBoxSizer* bSizer80;
	bSizer80 = new wxBoxSizer( wxHORIZONTAL );
	
	wxBoxSizer* bSizer81;
	bSizer81 = new wxBoxSizer( wxVERTICAL );
	
	m_staticText46 = new wxStaticText( this, wxID_ANY, _("Game engine version:"), wxDefaultPosition, wxDefaultSize, 0 );
	m_staticText46->Wrap( -1 );
	bSizer81->Add( m_staticText46, 0, wxRIGHT|wxLEFT, 5 );
	
	txtGameEngVersion = new wxTextCtrl( this, wxID_TXT_GAME_ENG_VER, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_READONLY );
	bSizer81->Add( txtGameEngVersion, 1, wxRIGHT|wxLEFT|wxEXPAND, 5 );
	
	
	bSizer80->Add( bSizer81, 0, wxEXPAND, 5 );
	
	wxBoxSizer* bSizer106;
	bSizer106 = new wxBoxSizer( wxVERTICAL );
	
	m_staticText64 = new wxStaticText( this, wxID_ANY, _("Desription:"), wxDefaultPosition, wxDefaultSize, 0 );
	m_staticText64->Wrap( -1 );
	bSizer106->Add( m_staticText64, 0, wxRIGHT|wxLEFT, 5 );
	
	txtPatchDesr = new wxTextCtrl( this, wxID_TXT_PATCH_DESC, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_READONLY );
	bSizer106->Add( txtPatchDesr, 1, wxRIGHT|wxLEFT|wxEXPAND, 5 );
	
	
	bSizer80->Add( bSizer106, 1, wxEXPAND, 5 );
	
	
	bSizer114->Add( bSizer80, 0, wxEXPAND, 5 );
	
	m_staticline42 = new wxStaticLine( this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL );
	bSizer114->Add( m_staticline42, 0, wxEXPAND | wxALL, 5 );
	
	wxBoxSizer* bSizer118;
	bSizer118 = new wxBoxSizer( wxHORIZONTAL );
	
	wxBoxSizer* bSizer119;
	bSizer119 = new wxBoxSizer( wxVERTICAL );
	
	m_staticText118 = new wxStaticText( this, wxID_ANY, _("DOSbox path:"), wxDefaultPosition, wxDefaultSize, 0 );
	m_staticText118->Wrap( -1 );
	bSizer119->Add( m_staticText118, 0, wxRIGHT|wxLEFT, 5 );
	
	wxBoxSizer* bSizer23;
	bSizer23 = new wxBoxSizer( wxHORIZONTAL );
	
	wxArrayString chDOSboxPathChoices;
	chDOSboxPath = new wxChoice( this, wxID_CH_DOSBOX_PATH, wxDefaultPosition, wxDefaultSize, chDOSboxPathChoices, 0 );
	chDOSboxPath->SetSelection( 0 );
	bSizer23->Add( chDOSboxPath, 1, wxEXPAND|wxBOTTOM|wxRIGHT|wxLEFT, 5 );
	
	btnDOSboxPath = new wxBitmapButton( this, wxID_BTN_DB_PATH, wxNullBitmap, wxDefaultPosition, wxDefaultSize, wxBU_AUTODRAW|wxBORDER_NONE );
	bSizer23->Add( btnDOSboxPath, 0, wxRIGHT, 5 );
	
	
	bSizer119->Add( bSizer23, 1, wxEXPAND, 5 );
	
	
	bSizer118->Add( bSizer119, 1, wxEXPAND, 5 );
	
	wxBoxSizer* bSizer120;
	bSizer120 = new wxBoxSizer( wxVERTICAL );
	
	bSizer120->SetMinSize( wxSize( 180,-1 ) );
	cbNoAutoexec = new wxCheckBox( this, wxID_CB_NO_AUTOEXEC, _("Disable autoexec.bat"), wxDefaultPosition, wxDefaultSize, 0 );
	bSizer120->Add( cbNoAutoexec, 0, wxALL, 5 );
	
	cbFullscreen = new wxCheckBox( this, wxID_CB_FULLSCREEN, _("Start fullscreen"), wxDefaultPosition, wxDefaultSize, 0 );
	bSizer120->Add( cbFullscreen, 0, wxBOTTOM|wxRIGHT|wxLEFT, 5 );
	
	
	bSizer118->Add( bSizer120, 0, wxEXPAND, 5 );
	
	m_staticline4 = new wxStaticLine( this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL );
	bSizer118->Add( m_staticline4, 0, wxEXPAND, 5 );
	
	wxBoxSizer* bSizer21;
	bSizer21 = new wxBoxSizer( wxVERTICAL );
	
	bSizer21->SetMinSize( wxSize( 200,-1 ) );
	m_staticText9 = new wxStaticText( this, wxID_ANY, _("Run mode:"), wxDefaultPosition, wxDefaultSize, 0 );
	m_staticText9->Wrap( -1 );
	bSizer21->Add( m_staticText9, 0, wxRIGHT|wxLEFT, 5 );
	
	wxArrayString chRunModeChoices;
	chRunMode = new wxChoice( this, wxID_CH_RUN_MODE, wxDefaultPosition, wxDefaultSize, chRunModeChoices, 0 );
	chRunMode->SetSelection( 0 );
	bSizer21->Add( chRunMode, 0, wxEXPAND|wxBOTTOM|wxRIGHT|wxLEFT, 5 );
	
	
	bSizer118->Add( bSizer21, 0, wxEXPAND, 5 );
	
	
	bSizer114->Add( bSizer118, 0, wxEXPAND, 5 );
	
	m_staticline43 = new wxStaticLine( this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL );
	bSizer114->Add( m_staticline43, 0, wxEXPAND | wxALL, 5 );
	
	wxBoxSizer* bSizer121;
	bSizer121 = new wxBoxSizer( wxHORIZONTAL );
	
	wxBoxSizer* bSizer22;
	bSizer22 = new wxBoxSizer( wxVERTICAL );
	
	m_staticText119 = new wxStaticText( this, wxID_ANY, _("Mod path:"), wxDefaultPosition, wxDefaultSize, 0 );
	m_staticText119->Wrap( -1 );
	bSizer22->Add( m_staticText119, 0, wxRIGHT|wxLEFT, 5 );
	
	wxBoxSizer* bSizer24;
	bSizer24 = new wxBoxSizer( wxHORIZONTAL );
	
	wxArrayString chModPathChoices;
	chModPath = new wxChoice( this, wxID_CH_MOD_PATH, wxDefaultPosition, wxDefaultSize, chModPathChoices, 0 );
	chModPath->SetSelection( 0 );
	bSizer24->Add( chModPath, 1, wxBOTTOM|wxRIGHT|wxLEFT, 5 );
	
	btnModPath = new wxBitmapButton( this, wxID_BTN_MOD_PATH, wxNullBitmap, wxDefaultPosition, wxDefaultSize, wxBU_AUTODRAW|wxBORDER_NONE );
	bSizer24->Add( btnModPath, 0, wxRIGHT, 5 );
	
	
	bSizer22->Add( bSizer24, 1, wxEXPAND, 5 );
	
	m_staticText42 = new wxStaticText( this, wxID_ANY, _("Options:"), wxDefaultPosition, wxDefaultSize, 0 );
	m_staticText42->Wrap( -1 );
	bSizer22->Add( m_staticText42, 0, wxRIGHT|wxLEFT, 5 );
	
	pgModOptions = new wxPropertyGrid(this, wxID_PG_MOD_OPTS, wxDefaultPosition, wxDefaultSize, wxPG_BOLD_MODIFIED|wxPG_DEFAULT_STYLE|wxPG_HIDE_CATEGORIES);
	bSizer22->Add( pgModOptions, 0, wxEXPAND|wxBOTTOM|wxRIGHT|wxLEFT, 5 );
	
	
	bSizer121->Add( bSizer22, 1, wxEXPAND, 5 );
	
	wxBoxSizer* bSizer122;
	bSizer122 = new wxBoxSizer( wxVERTICAL );
	
	bSizer122->SetMinSize( wxSize( 200,-1 ) );
	cbAllowCDmod = new wxCheckBox( this, wxID_CB_ALLOW_CD_MOD, _("Allow CD mod"), wxDefaultPosition, wxSize( -1,-1 ), 0 );
	bSizer122->Add( cbAllowCDmod, 0, wxBOTTOM|wxRIGHT|wxLEFT, 5 );
	
	cbModSaves = new wxCheckBox( this, wxID_CB_MOD_SAVES, _("Move SAVE games"), wxDefaultPosition, wxDefaultSize, 0 );
	cbModSaves->SetToolTip( _("Move SAVE folder with save games to mod folder and restores it when mod run again. So multiple mods can have their own sets of save games.") );
	
	bSizer122->Add( cbModSaves, 0, wxBOTTOM|wxRIGHT|wxLEFT, 5 );
	
	cbNoNight = new wxCheckBox( this, wxID_CB_NO_NIGHT, _("Disable night vision"), wxDefaultPosition, wxDefaultSize, 0 );
	bSizer122->Add( cbNoNight, 0, wxBOTTOM|wxRIGHT|wxLEFT, 5 );
	
	cbTreesRand = new wxCheckBox( this, wxID_CB_TREES_RAND, _("Randomize trees"), wxDefaultPosition, wxDefaultSize, 0 );
	bSizer122->Add( cbTreesRand, 0, wxBOTTOM|wxRIGHT|wxLEFT, 5 );
	
	m_staticText43 = new wxStaticText( this, wxID_ANY, _("Unit randomizer mode:"), wxDefaultPosition, wxDefaultSize, 0 );
	m_staticText43->Wrap( -1 );
	bSizer122->Add( m_staticText43, 0, wxRIGHT|wxLEFT, 5 );
	
	wxArrayString chRandomizeModeChoices;
	chRandomizeMode = new wxChoice( this, wxID_CH_RAND_MODE, wxDefaultPosition, wxDefaultSize, chRandomizeModeChoices, 0 );
	chRandomizeMode->SetSelection( 0 );
	bSizer122->Add( chRandomizeMode, 0, wxEXPAND|wxBOTTOM|wxRIGHT|wxLEFT, 5 );
	
	
	bSizer121->Add( bSizer122, 0, wxEXPAND, 5 );
	
	
	bSizer114->Add( bSizer121, 0, wxEXPAND, 5 );
	
	m_staticline44 = new wxStaticLine( this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL );
	bSizer114->Add( m_staticline44, 0, wxEXPAND | wxALL, 5 );
	
	m_staticText120 = new wxStaticText( this, wxID_ANY, _("Spellcross mod builder status:"), wxDefaultPosition, wxDefaultSize, 0 );
	m_staticText120->Wrap( -1 );
	bSizer114->Add( m_staticText120, 0, wxRIGHT|wxLEFT, 5 );
	
	textOutput = new wxTextCtrl( this, wxID_TEXT_OUTPUT, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_MULTILINE|wxTE_READONLY );
	bSizer114->Add( textOutput, 1, wxEXPAND|wxBOTTOM|wxRIGHT|wxLEFT, 5 );
	
	wxBoxSizer* bSizer123;
	bSizer123 = new wxBoxSizer( wxHORIZONTAL );
	
	bSizer123->SetMinSize( wxSize( -1,120 ) );
	btnRunOrig = new wxButton( this, wxID_BTN_RUN_ORIG, _("Run Original"), wxDefaultPosition, wxSize( -1,-1 ), 0 );
	btnRunOrig->SetMinSize( wxSize( 130,-1 ) );
	
	bSizer123->Add( btnRunOrig, 0, wxALL|wxEXPAND, 5 );
	
	wxBoxSizer* bSizer42;
	bSizer42 = new wxBoxSizer( wxVERTICAL );
	
	bSizer42->SetMinSize( wxSize( 150,-1 ) );
	btnSaveWDorig = new wxButton( this, wxID_BTN_SAVE_WD_ORIG, _("Backup\nWORKDIR"), wxDefaultPosition, wxDefaultSize, 0 );
	bSizer42->Add( btnSaveWDorig, 1, wxALL|wxEXPAND, 5 );
	
	btnRestoreWDorig = new wxButton( this, wxID_BTN_RESTORE_WD_ORIG, _("Restore\nWORKDIR"), wxDefaultPosition, wxDefaultSize, 0 );
	bSizer42->Add( btnRestoreWDorig, 1, wxALL|wxEXPAND, 5 );
	
	
	bSizer123->Add( bSizer42, 0, wxEXPAND, 5 );
	
	
	bSizer123->Add( 0, 0, 1, wxEXPAND, 5 );
	
	btnModInfo = new wxButton( this, wxID_BTN_MOD_INFO, _("Show\nMod Info"), wxDefaultPosition, wxSize( -1,-1 ), 0 );
	btnModInfo->SetMinSize( wxSize( 130,-1 ) );
	
	bSizer123->Add( btnModInfo, 0, wxALL|wxEXPAND, 5 );
	
	
	bSizer123->Add( 0, 0, 1, wxEXPAND, 5 );
	
	wxBoxSizer* bSizer421;
	bSizer421 = new wxBoxSizer( wxVERTICAL );
	
	bSizer421->SetMinSize( wxSize( 150,-1 ) );
	btnSaveWDmod = new wxButton( this, wxID_BTN_SAVE_WD_MOD, _("Backup\nWORKDIR"), wxDefaultPosition, wxDefaultSize, 0 );
	bSizer421->Add( btnSaveWDmod, 1, wxEXPAND|wxALL, 5 );
	
	btnRestoreWDmod = new wxButton( this, wxID_BTN_RESTORE_WD_MOD, _("Restore\nWORKDIR"), wxDefaultPosition, wxDefaultSize, 0 );
	bSizer421->Add( btnRestoreWDmod, 1, wxALL|wxEXPAND, 5 );
	
	
	bSizer123->Add( bSizer421, 0, wxEXPAND, 5 );
	
	btnRunMod = new wxButton( this, wxID_BTN_RUN_MOD, _("Run Mod"), wxDefaultPosition, wxSize( -1,-1 ), 0 );
	btnRunMod->SetMinSize( wxSize( 130,-1 ) );
	
	bSizer123->Add( btnRunMod, 0, wxALL|wxEXPAND, 5 );
	
	
	bSizer114->Add( bSizer123, 0, wxEXPAND, 5 );
	
	
	this->SetSizer( bSizer114 );
	this->Layout();
	
	this->Centre( wxBOTH );
	

	// </wxFormsBuilder> - Section auto-inserted from 'forms.cpp' class 'FormMain' on 2026-10-28 09:01:06
    
    // ------------ no edit above (auto generated by wxFormBuilder) ----------------
	m_ini = ini;
	m_th_proc = NULL;
	form_edit = NULL;

	SetTitle(string_format("Spellcross Mod Launcher (%s)",str_ver_label));

	wxIcon ico;
	ico.LoadFile("IDI_SPELCROS",wxBITMAP_TYPE_ICO_RESOURCE);
	if(ico.IsOk())
		btnRunOrig->SetBitmap(ico);
	btnRunOrig->SetBitmapPosition(wxDirection::wxBOTTOM);
	btnRunOrig->SetBitmapMargins(0,5);

	ico.LoadFile("IDI_SPELL_MOD",wxBITMAP_TYPE_ICO_RESOURCE);
	if(ico.IsOk())
		btnRunMod->SetBitmap(ico);
	btnRunMod->SetBitmapPosition(wxDirection::wxBOTTOM);
	btnRunMod->SetBitmapMargins(0,5);
	
	btnModInfo->SetBitmap(LoadSVGiconsBundle("IDR_INFO").GetBitmap(wxSize(32,32)));
	btnModInfo->SetBitmapPosition(wxDirection::wxBOTTOM);
	btnModInfo->SetBitmapMargins(0,5);

	btnSaveWDorig->SetBitmap(LoadSVGiconsBundle("IDR_SAVE").GetBitmap(wxSize(24,24)));
	btnSaveWDorig->SetBitmapMargins(5,0);
	btnRestoreWDorig->SetBitmap(LoadSVGiconsBundle("IDR_RELOAD").GetBitmap(wxSize(24,24)));
	btnRestoreWDorig->SetBitmapMargins(5,0);
	btnSaveWDmod->SetBitmap(LoadSVGiconsBundle("IDR_SAVE").GetBitmap(wxSize(24,24)));
	btnSaveWDmod->SetBitmapMargins(5,0);
	btnRestoreWDmod->SetBitmap(LoadSVGiconsBundle("IDR_RELOAD").GetBitmap(wxSize(24,24)));
	btnRestoreWDmod->SetBitmapMargins(5,0);
	
	auto op_sz = FromDIP(wxSize(16,16));
	btnSpellPath->SetBitmap(LoadSVGiconsBundle("IDR_OPEN3").GetBitmap(op_sz));
	btnSpellPath->SetBitmapHover(LoadSVGiconsBundle("IDR_OPEN2").GetBitmap(op_sz));
	btnSpellcdPath->SetBitmap(LoadSVGiconsBundle("IDR_OPEN3").GetBitmap(op_sz));
	btnSpellcdPath->SetBitmapHover(LoadSVGiconsBundle("IDR_OPEN2").GetBitmap(op_sz));
	btnDOSboxPath->SetBitmap(LoadSVGiconsBundle("IDR_OPEN3").GetBitmap(op_sz));
	btnDOSboxPath->SetBitmapHover(LoadSVGiconsBundle("IDR_OPEN2").GetBitmap(op_sz));
	btnModPath->SetBitmap(LoadSVGiconsBundle("IDR_OPEN3").GetBitmap(op_sz));
	btnModPath->SetBitmapHover(LoadSVGiconsBundle("IDR_OPEN2").GetBitmap(op_sz));

	mmExit->SetBitmaps(LoadSVGiconsBundle("IDR_EXIT"));
	
	msmSaveOrigItem->SetBitmaps(LoadSVGiconsBundle("IDR_SAVE"));
	msmSaveModItem->SetBitmaps(LoadSVGiconsBundle("IDR_SAVE"));
	mmSaveWDorg->SetBitmaps(LoadSVGiconsBundle("IDR_SAVE"));
	mmSaveWDmod->SetBitmaps(LoadSVGiconsBundle("IDR_SAVE"));
	mmSaveOrig->SetBitmaps(LoadSVGiconsBundle("IDR_RELOAD"));
	mmSaveMod->SetBitmaps(LoadSVGiconsBundle("IDR_RELOAD"));
	mmRestoreWDorg->SetBitmaps(LoadSVGiconsBundle("IDR_RELOAD"));
	mmRestoreWDmod->SetBitmaps(LoadSVGiconsBundle("IDR_RELOAD"));
	mmSaveEditOrig->SetBitmaps(LoadSVGiconsBundle("IDR_EDIT"));
	mmSaveEditMod->SetBitmaps(LoadSVGiconsBundle("IDR_EDIT"));	
	mmSaveCheckOrig->SetBitmaps(LoadSVGiconsBundle("IDR_RELOAD"));
	mmSaveCheckMod->SetBitmaps(LoadSVGiconsBundle("IDR_RELOAD"));

	mmModPath->SetBitmaps(LoadSVGiconsBundle("IDR_OPEN"));
	mmSpellPath->SetBitmaps(LoadSVGiconsBundle("IDR_OPEN"));
	mmSpellcdPath->SetBitmaps(LoadSVGiconsBundle("IDR_OPEN"));
	mmDosboxPath->SetBitmaps(LoadSVGiconsBundle("IDR_OPEN"));

	mmInstall->SetBitmaps(LoadSVGiconsBundle("IDR_INSTALL"));
	mmPatch->SetBitmaps(LoadSVGiconsBundle("IDR_EDIT"));
	mmPatchInfo->SetBitmaps(LoadSVGiconsBundle("IDR_INFO"));
	mmEditDOSboxCfg->SetBitmaps(LoadSVGiconsBundle("IDR_EDIT"));
	mmEditModDEF->SetBitmaps(LoadSVGiconsBundle("IDR_EDIT"));
	mmEditSpellCfg->SetBitmaps(LoadSVGiconsBundle("IDR_EDIT"));

	mmBuildLaunch->SetBitmaps(LoadSVGiconsBundle("IDR_BUILD"));
	mmModBuild->SetBitmaps(LoadSVGiconsBundle("IDR_BUILD"));
	mmModBuildForce->SetBitmaps(LoadSVGiconsBundle("IDR_BUILD"));
	mmModBuildNoCheck->SetBitmaps(LoadSVGiconsBundle("IDR_BUILD"));
	mmModBuildSwap->SetBitmaps(LoadSVGiconsBundle("IDR_BUILD"));
	mmModRestore->SetBitmaps(LoadSVGiconsBundle("IDR_RELOAD"));
	mmModCleanup->SetBitmaps(LoadSVGiconsBundle("IDR_CLOSE"));
	mmCfgRandomizer->SetBitmaps(LoadSVGiconsBundle("IDR_EDIT"));
	mmCfgTreesRand->SetBitmaps(LoadSVGiconsBundle("IDR_EDIT"));

	mmRunSetupBat->SetBitmaps(LoadSVGiconsBundle("IDR_SETUP"));
	mmRunOrig->SetBitmaps(LoadSVGiconsBundle("IDR_START"));
	mmRunMod->SetBitmaps(LoadSVGiconsBundle("IDR_START"));

	mmModInfo->SetBitmaps(LoadSVGiconsBundle("IDR_INFO"));
	mmAbout->SetBitmaps(LoadSVGiconsBundle("IDR_INFO"));
	mmHelp->SetBitmaps(LoadSVGiconsBundle("IDR_INFO"));

	// auto check save games consistency before run
	mmAutoCheckSave->Check(m_ini->GetBoolValue("SETUP","auto_check_saves",false));
	
	// check limits on build?
	mmModOptPruneArch->Check(m_ini->GetBoolValue("SETUP","prune_archives",false));

	// try pruning archives?
	mmModOptCheckLimits->Check(m_ini->GetBoolValue("SETUP","check_limits",true));
		
	// try load last units randomizer preset
	auto c_rand_path = m_ini->GetValue("PATH","units_randomizer_preset");
	if(c_rand_path)
		m_randomizer.LoadIni(c_rand_path);

	// try load trees randomzier presets
	m_tree_randomizer.LoadINIpresets(m_ini,"PATH","tree_randomizer_preset");	
	m_tree_randomizer.m_exclude_autosave = m_ini->GetBoolValue("SETUP","tree_randomizer_exclude_autosave",true);
	m_tree_randomizer.m_exclude_all_saves = m_ini->GetBoolValue("SETUP","tree_randomizer_exclude_allsaves",true);

    FillChoicePaths(chSpellPath, m_ini, "PATH", "spellcross_dir");
    FillChoicePaths(chSpellCdPath,m_ini,"PATH","spellcross_cd_dir");
    FillChoicePaths(chDOSboxPath,m_ini,"PATH","dosbox_path");
    FillChoicePaths(chModPath,m_ini,"PATH","mod_path");

	// run mode selector
	chRunMode->Clear();
	chRunMode->Append("DOSbox");
	chRunMode->Append("Win32");
	chRunMode->SetStringSelection(m_ini->GetValue("SETUP","run_mode","DOSbox"));

	// find executables
	auto spell_dir = GetPathChoiceLastPath(chSpellPath);
	ListSpellExecutables(spell_dir,chSpellExec);
	auto spell_exe = std::string(m_ini->GetValue("PATH","spellcross_executable","SPELCROS.EXE"));
	chSpellExec->SetStringSelection(toupper(spell_exe));

	// fill drive letters
	wxArrayString volumes = wxFSVolume::GetVolumes();
	chVirtCD->Freeze();
	chVirtCD->Clear();
	for(int vol = 'D'; vol <= 'Z'; vol++)
		chVirtCD->Append(string_format("%c",vol));
	if(!chVirtCD->SetStringSelection(m_ini->GetValue("SETUP","spellcross_cd_volume","S")) && chVirtCD->GetCount())
		chVirtCD->Select(chRunMode->GetCount() - 1);
	chVirtCD->Thaw();

	// units randomizer mode
	chRandomizeMode->Append("Off");
	chRandomizeMode->Append("Map rules");
	chRandomizeMode->Append("Local rules");
	chRandomizeMode->Select(0);
	chRandomizeMode->Select(m_ini->GetLongValue("SETUP","units_randomize",0));

	// load other options
	cbNoAutoexec->SetValue(m_ini->GetBoolValue("SETUP","DOSbox_no_autoexec",false));
	cbFullscreen->SetValue(m_ini->GetBoolValue("SETUP","DOSbox_fullscreen",false));
	cbAllowCDmod->SetValue(m_ini->GetBoolValue("SETUP","allow_cd_mod",true));	
	cbModSaves->SetValue(m_ini->GetBoolValue("SETUP","move_mod_saves",false));
	cbNoNight->SetValue(m_ini->GetBoolValue("SETUP","disable_night_vission",false));
	cbTreesRand->SetValue(m_ini->GetBoolValue("SETUP","trees_randomize",false));
		
	if(CheckModSaves())
		cbModSaves->SetValue(true);
		
			
	Bind(wxEVT_CLOSE_WINDOW,&FormMain::OnClose,this);
	Bind(wxEVT_COMMAND_MENU_SELECTED,&FormMain::OnExit,this,wxID_MM_EXIT);
	Bind(wxEVT_COMMAND_MENU_SELECTED,&FormMain::OnAbout,this,wxID_MM_ABOUT);
	Bind(wxEVT_COMMAND_MENU_SELECTED,&FormMain::OnHelp,this,wxID_MM_HELP);
	Bind(wxEVT_COMMAND_MENU_SELECTED,&FormMain::OnEdit,this,wxID_MM_EDIT_SPELLCFG);
	Bind(wxEVT_COMMAND_MENU_SELECTED,&FormMain::OnEdit,this,wxID_MM_EDIT_MOD_DEF);
	Bind(wxEVT_COMMAND_MENU_SELECTED,&FormMain::OnEditDOSboxConf,this,wxID_MM_EDIT_DOSBOX_CFG);
    Bind(wxEVT_COMMAND_CHOICE_SELECTED,&FormMain::OnSelectSpellPath,this,wxID_CH_SPELL_PATH);
    Bind(wxEVT_COMMAND_CHOICE_SELECTED,&FormMain::OnSelectSpellPath,this,wxID_CH_SPELLCD_PATH);
    Bind(wxEVT_COMMAND_CHOICE_SELECTED,&FormMain::OnSelectDOSboxPath,this,wxID_CH_DOSBOX_PATH);
    Bind(wxEVT_COMMAND_CHOICE_SELECTED,&FormMain::OnSelectModPath,this,wxID_CH_MOD_PATH);
	Bind(wxEVT_COMMAND_CHOICE_SELECTED,&FormMain::OnChangeExe,this,wxID_CH_SPELL_EXE);

	Bind(wxEVT_COMMAND_MENU_SELECTED,&FormMain::OnBuildLaunchFiles,this,wxID_MM_BUILD_LAUNCH);
	Bind(wxEVT_COMMAND_MENU_SELECTED,&FormMain::OnBuildMod,this,wxID_MM_MOD_BUILD);
	Bind(wxEVT_COMMAND_MENU_SELECTED,&FormMain::OnBuildMod,this,wxID_MM_MOD_BUILD_FORCE);
	Bind(wxEVT_COMMAND_MENU_SELECTED,&FormMain::OnBuildMod,this,wxID_MM_MOD_BUILD_NO_CHECK);
	Bind(wxEVT_COMMAND_MENU_SELECTED,&FormMain::OnBuildMod,this,wxID_MM_MOD_BUILD_SWAP);
	Bind(wxEVT_COMMAND_MENU_SELECTED,&FormMain::OnBuildMod,this,wxID_MM_MOD_RESTORE);
	Bind(wxEVT_COMMAND_MENU_SELECTED,&FormMain::OnCleanupMod,this,wxID_MM_MOD_CLEAN);

	Bind(wxEVT_COMMAND_MENU_SELECTED,&FormMain::OnInstallGame,this,wxID_MM_INSTALL);
	Bind(wxEVT_COMMAND_MENU_SELECTED,&FormMain::OnPatchExe,this,wxID_MM_PATCH);
	Bind(wxEVT_COMMAND_MENU_SELECTED,&FormMain::OnPatchInfo,this,wxID_MM_PATCH_INFO);
	
	Bind(wxEVT_COMMAND_BUTTON_CLICKED,&FormMain::OnRunGame,this,wxID_BTN_RUN_ORIG);
	Bind(wxEVT_COMMAND_BUTTON_CLICKED,&FormMain::OnRunGame,this,wxID_BTN_RUN_MOD);	
	Bind(wxEVT_COMMAND_MENU_SELECTED,&FormMain::OnRunGame,this,wxID_MM_RUN_ORIG);
	Bind(wxEVT_COMMAND_MENU_SELECTED,&FormMain::OnRunGame,this,wxID_MM_RUN_MOD);
	Bind(wxEVT_COMMAND_MENU_SELECTED,&FormMain::OnRunGameSetup,this,wxID_MM_RUN_SETUPBAT);

	Bind(wxEVT_COMMAND_MENU_SELECTED,&FormMain::OnModInfo,this,wxID_MM_MOD_INFO);
	Bind(wxEVT_COMMAND_BUTTON_CLICKED,&FormMain::OnModInfo,this,wxID_BTN_MOD_INFO);
	Bind(wxEVT_COMMAND_MENU_SELECTED,&FormMain::OnUnitRandomizeConfig,this,wxID_MM_CFG_RANDOMIZER);
	Bind(wxEVT_COMMAND_MENU_SELECTED,&FormMain::OnTreesRandomizeConfig,this,wxID_MM_CFG_TREES_RAND);
		

	Bind(wxEVT_COMMAND_MENU_SELECTED,&FormMain::OnBackupSaveWD,this,wxID_MM_SAVE_WD_ORG);
	Bind(wxEVT_COMMAND_MENU_SELECTED,&FormMain::OnBackupSaveWD,this,wxID_MM_RESTORE_WD_ORG);
	Bind(wxEVT_COMMAND_MENU_SELECTED,&FormMain::OnBackupSaveWD,this,wxID_MM_SAVE_WD_MOD);
	Bind(wxEVT_COMMAND_MENU_SELECTED,&FormMain::OnBackupSaveWD,this,wxID_MM_RESTORE_WD_MOD);

	Bind(wxEVT_COMMAND_BUTTON_CLICKED,&FormMain::OnBackupSaveWD,this,wxID_BTN_SAVE_WD_ORIG);
	Bind(wxEVT_COMMAND_BUTTON_CLICKED,&FormMain::OnBackupSaveWD,this,wxID_BTN_RESTORE_WD_ORIG);
	Bind(wxEVT_COMMAND_BUTTON_CLICKED,&FormMain::OnBackupSaveWD,this,wxID_BTN_SAVE_WD_MOD);
	Bind(wxEVT_COMMAND_BUTTON_CLICKED,&FormMain::OnBackupSaveWD,this,wxID_BTN_RESTORE_WD_MOD);
	Bind(wxEVT_COMMAND_MENU_SELECTED,&FormMain::OnBackupSave,this,wxID_MM_SAVE_ORIG);
	Bind(wxEVT_COMMAND_MENU_SELECTED,&FormMain::OnBackupSave,this,wxID_MM_SAVE_MOD);
	Bind(wxEVT_COMMAND_MENU_SELECTED,&FormMain::OnSaveEdit,this,wxID_MM_SAVE_EDIT_ORIG);
	Bind(wxEVT_COMMAND_MENU_SELECTED,&FormMain::OnSaveEdit,this,wxID_MM_SAVE_EDIT_MOD);
	Bind(wxEVT_COMMAND_MENU_SELECTED,&FormMain::OnSaveCheck,this,wxID_MM_SAVE_CHECK_ORIG);
	Bind(wxEVT_COMMAND_MENU_SELECTED,&FormMain::OnSaveCheck,this,wxID_MM_SAVE_CHECK_MOD);

	Bind(wxEVT_COMMAND_BUTTON_CLICKED,&FormMain::OnSelectSpellPath,this,wxID_BTN_SPELL_PATH);
	Bind(wxEVT_COMMAND_BUTTON_CLICKED,&FormMain::OnSelectSpellPath,this,wxID_BTN_SPELLCD_PATH);
	Bind(wxEVT_COMMAND_MENU_SELECTED,&FormMain::OnSelectSpellPath,this,wxID_MM_SPELL_PATH);
	Bind(wxEVT_COMMAND_MENU_SELECTED,&FormMain::OnSelectSpellPath,this,wxID_MM_SPELLCD_PATH);
	Bind(wxEVT_COMMAND_BUTTON_CLICKED,&FormMain::OnSelectDOSboxPath,this,wxID_BTN_DB_PATH);
	Bind(wxEVT_COMMAND_MENU_SELECTED,&FormMain::OnSelectDOSboxPath,this,wxID_MM_DOSBOX_PATH);
	Bind(wxEVT_COMMAND_BUTTON_CLICKED,&FormMain::OnSelectModPath,this,wxID_BTN_MOD_PATH);
	Bind(wxEVT_COMMAND_MENU_SELECTED,&FormMain::OnSelectModPath,this,wxID_MM_MOD_PATH);

	Bind(wxEVT_COMMAND_CHECKBOX_CLICKED,&FormMain::OnModSaveSource,this,wxID_CB_MOD_SAVES);
	Bind(wxEVT_PG_CHANGED,&FormMain::OnModOptionChange,this,wxID_PG_MOD_OPTS);
	
	
	
	Bind(wxEVT_THREAD,&FormMain::OnBuildModEvent,this,wxID_PROC_THREAD);

	sbar->SetFieldsCount(1);

	/*wxMessageDialog dial(this,get_local_time_str(),_("Test"),wxICON_INFORMATION);
	dial.ShowModal();*/
	
	// check mod state and offer restore
	SpellMod mod;
	SpellMod::Config config;
	config.state_ini_path = std::filesystem::path(GetExecutableDir()) / str_mod_state_ini_none;
	bool something_to_restore;
	mod.CheckRestoreMod(config,something_to_restore);
	if(something_to_restore)
	{
		wxMessageDialog dial(this,"Game archives seems to be in modified state. Possibly due to system crash during last run?\nRestore original state before doing anything (recommended)?",_("Restore original game?"),wxYES_NO | wxNO_DEFAULT | wxICON_QUESTION);
		if(dial.ShowModal() == wxID_YES)
		{
			wxCommandEvent evt;
			evt.SetId(wxID_MM_MOD_RESTORE);
			FormMain::OnBuildMod(evt);
		}
	}

	FillModOptions();
	LogFile::SetIndent(+1);
	CheckExeVersion();
	LogFile::SetIndent(-1);

	LogFile::Write("FormMain constructor done\n");


	/*UnitRandomizerGlobRule rule;
	rule.unit_list ={0,1,2};
	rule.probab_list = {25.0,50.0,25.0};
	auto list = rule.Randomize(100);*/

	/*auto str = string_format("%s",std::wstring(L"pokus mimometčíci"));
	return;*/
}

FormMain::~FormMain()
{
}

// on form close
void FormMain::OnClose(wxCloseEvent& ev)
{
	if(ev.GetId() == wxID_FORM_TREES_RAND)
	{
		return;
	}

	if(m_randomizer.m_path.empty())
	{
		// auto save randomizer setup if not previously loaded preset
		auto rand_path = GetExecutableDir() / "randomizer.ini";
		m_randomizer.SaveIni(rand_path);
	}
	m_ini->SetValue("PATH","units_randomizer_preset",m_randomizer.m_path.string().c_str(),"; Last units randomize preset");

	// trees randomizer preset(s)
	m_tree_randomizer.SaveINIpresets(m_ini,"PATH","tree_randomizer_preset");
	m_ini->SetBoolValue("SETUP","tree_randomizer_exclude_autosave",m_tree_randomizer.m_exclude_autosave,"; exclude visited maps in autosave");
	m_ini->SetBoolValue("SETUP","tree_randomizer_exclude_allsaves",m_tree_randomizer.m_exclude_all_saves,"; exclude visited maps in all saves");
		
	SaveChoicePaths(chSpellPath,m_ini,"PATH","spellcross_dir","; Spellcross installation path");
	SaveChoicePaths(chSpellCdPath,m_ini,"PATH","spellcross_cd_dir","; Spellcross CD copy path (if applicable)");
	SaveChoicePaths(chDOSboxPath,m_ini,"PATH","dosbox_path","; DOSbox executable path (if exist)");
	SaveChoicePaths(chModPath,m_ini,"PATH","mod_path","; Spellcross mod path");
	
	auto spell_exec = std::string(chSpellExec->GetStringSelection());
	if(spell_exec != str_choice_none)
		m_ini->SetValue("PATH","spellcross_executable",spell_exec.c_str(),"; Spellcross executable to run");

	m_ini->SetValue("SETUP","run_mode",chRunMode->GetStringSelection(),"; Spellcross execution mode");
	m_ini->SetValue("SETUP","spellcross_cd_volume",chVirtCD->GetStringSelection(),"; Virtual CD drive letter");
	m_ini->SetBoolValue("SETUP","auto_check_saves",GetMenuBar()->FindItem(wxID_MM_AUTO_CHECK_SAVE)->IsChecked(),"; auto check save games consistency before run");
	m_ini->SetBoolValue("SETUP","check_limits",mmModOptCheckLimits->IsChecked(),"; check game archive limits on build");
	m_ini->SetBoolValue("SETUP","prune_archives",mmModOptPruneArch->IsChecked(),"; prune game archives on build");

	
	
	m_ini->SetBoolValue("SETUP","DOSbox_no_autoexec",cbNoAutoexec->GetValue(), "; Disable autoexec for DOSbox");
	m_ini->SetBoolValue("SETUP","DOSbox_fullscreen",cbFullscreen->GetValue(), "; Run in fulscreen in DOSbox");
	m_ini->SetBoolValue("SETUP","allow_cd_mod",cbAllowCDmod->GetValue(), "; Allow modification of CD game archives");
	m_ini->SetLongValue("SETUP","units_randomize",chRandomizeMode->GetSelection(),"; Units randomization");
	m_ini->SetLongValue("SETUP","trees_randomize",cbTreesRand->GetValue(),"; Trees randomization");
	m_ini->SetBoolValue("SETUP","move_mod_saves",cbModSaves->GetValue(), "; Move save games with the mod");	
	m_ini->SetBoolValue("SETUP","disable_night_vission",cbNoNight->GetValue(),"; Disable night vission in missions");

	

	// default window size
	m_ini->SetLongValue("STATE","win_x_size",GetSize().GetWidth());
	m_ini->SetLongValue("STATE","win_y_size",GetSize().GetHeight());
	m_ini->SetBoolValue("STATE","win_maximize",IsMaximized());

	ev.Skip();
}
void FormMain::OnExit(wxCommandEvent& event)
{
    Close(true);
}

// about message
void FormMain::OnAbout(wxCommandEvent& event)
{
    auto form = new FormAbout(this,str_ver_label);
    if(form->ShowModal() == wxID_OK)
    {
        // --- confirmed
    }
    delete form;
}

// show help
void FormMain::OnHelp(wxCommandEvent& event)
{
	auto dir = GetExecutableDir();
	auto path = std::filesystem::path(dir) / "help" / "help_eng.html";	
	auto hinst = ShellExecute(NULL, L"open", path.wstring().c_str(), NULL, NULL, SW_SHOWNORMAL);
	if((int)hinst <= 32)
	{
		// failed
		wxMessageDialog dial(this,string_format("Cannot open help HTML:\n%s:\n\nThe file is either not found or it is blocked by system setup. Try to open manually in tool's folder.",path),_("Opening help..."),wxICON_ERROR);
		dial.ShowModal();
	}
}

// text editor
void FormMain::OnEdit(wxCommandEvent& event)
{	
	std::filesystem::path file_path;
	if(event.GetId() == wxID_MM_EDIT_SPELLCFG)
	{
		auto spell_dir = GetPathChoiceLastPath(chSpellPath);
		if(spell_dir.empty())
			return;	
		file_path = std::filesystem::path(spell_dir) / "SPELCROS.CFG";
	}
	else if(event.GetId() == wxID_MM_EDIT_MOD_DEF)
	{
		auto mod_path = GetPathChoiceLastPath(chModPath);
		if(mod_path.empty())
			return;
		file_path = std::filesystem::path(mod_path);
	}
	else
		return;
	EditFile(file_path);	
}

// game installer
void FormMain::OnInstallGame(wxCommandEvent& event)
{
	// prompt
	{
		wxMessageDialog dial(this,string_format("INSTALLING SPELLCROS\n\nThis is simple game installer that will unpack game data from archive INSTALL.DTA located in DATA folder of original Spellcross CD.\nYou have to select the INSTALL.DTA file from your CD path and target directory to install the game.\n\nContinue to install?"),"Install Spellcross game ...",wxYES_NO | wxICON_QUESTION);
		if(dial.ShowModal() != wxID_YES)
			return;
	}
	
	// select CD path
	auto cd_path = GetPathChoiceLastPath(chSpellCdPath);
	auto dir = std::filesystem::path(cd_path).wstring();
	auto name = "INSTALL.DTA";
	wxFileDialog openFileDialog(this,"Select game installer DTA archive",dir,name,"Spellcross (INSTALL.DTA)|INSTALL.DTA",
		wxFD_OPEN|wxFD_FILE_MUST_EXIST);
	if(openFileDialog.ShowModal() == wxID_CANCEL)
		return;
	auto dta_path = std::filesystem::path(openFileDialog.GetPath().ToStdWstring());

	// auto select CD path
	auto cd_dir = dta_path.parent_path().parent_path();
	chSpellCdPath->Insert(cd_dir.wstring(),0);
	chSpellCdPath->SetStringSelection(cd_dir.wstring());
	ChoiceCheckPaths(chSpellCdPath);

	// select target diretory path
	auto dest_dir = GetPathChoiceLastPath(chSpellPath);
	wxDirDialog saveDirDialog(this,"Select target directory to install",dest_dir,wxDD_DIR_MUST_EXIST);
	if(saveDirDialog.ShowModal() == wxID_CANCEL)
		return;	
	std::filesystem::path install_path = saveDirDialog.GetPath().ToStdWstring();

	// confirm
	{
		wxMessageDialog dial(this,string_format("INSTALLING SPELLCROS\n\nInstallation source file:\n%s\n\nTarget directory to which Spellcross will be installed:\n%s\n\nAll files in target directory will be overwritten! Continue?",dta_path,install_path),"Install Spellcross game ...",wxYES_NO | wxICON_QUESTION);
		if(dial.ShowModal() != wxID_YES)
			return;
	}

	// try install
	if(SpellInstall::InstallDTA(dta_path,install_path))
	{
		wxMessageBox(string_format("Spellcross installation failed! %s",SpellInstall::m_last_error),"Error",wxICON_ERROR);
		return;
	}
	wxMessageBox(string_format("Spellcross installation to folder \"%s\" done!",install_path),"Info",wxICON_INFORMATION);
	
	// auto select install path
	chSpellPath->Insert(install_path.wstring(),0);
	chSpellPath->SetStringSelection(install_path.wstring());
	ChoiceCheckPaths(chSpellPath);

	// list EXE
	CheckExeVersion();
	ListSpellExecutables(install_path,chSpellExec);
	
	// is it patchable?
	std::string spell_exe = chSpellExec->GetStringSelection().ToStdString();
	std::vector<SpellLaunch::GameVersion> patch_list;
	if(SpellLaunch::PatchExe(install_path,spell_exe,patch_list) || patch_list.empty())
		return;

	// prompt patch?
	wxMessageDialog dial(this,string_format("INSTALLING SPELLCROS\n\nDetected potentially patchable version of %s.\n\nTry patch it?",spell_exe),"Installing Spellcross game ...",wxYES_NO | wxICON_QUESTION);
	if(dial.ShowModal() != wxID_YES)
		return;
	OnPatchExe(event);
}

// game patcher
void FormMain::OnPatchExe(wxCommandEvent& event)
{
	std::filesystem::path spell_dir = GetPathChoiceLastPath(chSpellPath);
	std::string spell_exe = chSpellExec->GetStringSelection().ToStdString();
	if(spell_dir.empty() || !std::filesystem::exists(spell_dir))
	{
		wxMessageBox(string_format("No or invalid Spellcross path selected!"),"Error",wxICON_ERROR);
		return;
	}
	auto exe_path = spell_dir / spell_exe;
	if(exe_path.empty() || !std::filesystem::exists(exe_path))
	{
		wxMessageBox(string_format("No or invalid EXE file selected!"),"Error",wxICON_ERROR);
		return;
	}
	
	// get source versions
	SpellLaunch::GameVersion orig_ver;
	SpellLaunch::GameEngineVersion(spell_dir, spell_exe, orig_ver);

	// first check if we have compatible EXE
	std::vector<SpellLaunch::GameVersion> patch_list;
	if(SpellLaunch::PatchExe(spell_dir, spell_exe, patch_list))
	{
		wxMessageBox(SpellLaunch::m_last_error,"Error",wxICON_INFORMATION);
		return;
	}

	// list of patch version
	std::vector<std::string> patch_names;
	for(auto &ver: patch_list)
		patch_names.push_back(ver.version_name);

	std::string spell_bak = "SPELORIG.EXE";
	std::string msg = string_format("This tool will try to patch SPELCROS.EXE using one the available patches.\nFollowing options available:\n");
	for(int k = 0; k < patch_list.size(); k++)
	{
		auto& ver = patch_list[k];
		msg += string_format("  #%d: %s\n", k+1, ver.version_name);
		msg += string_format("   - Max FS archive files count: %d\n",ver.fs_count_limit);
		msg += string_format("   - Max FSU archive unit count: ~%d\n",ver.fsu_count_limit);
		msg += string_format("   - Max unit types: %d\n",ver.unit_types_limit);
		msg += string_format("   - Max upgrade limit: %d\n",ver.upg_limit);
		msg += "\n";
	}

	msg += string_format("It will backup original %s to %s.\n\nContinue?",spell_exe,spell_bak);
	
	// show prompt
	FormPatch form_patch(this,wxID_FORM_PATCH);
	form_patch.SetOptions(patch_names);
	form_patch.SetMessage(msg, orig_ver.version_name);	
	if(!form_patch.ShowModal())
		return;

	// select patch option
	auto target_ver_str = form_patch.GetOption();
	auto vid = std::ranges::find_if(patch_list, [target_ver_str](const SpellLaunch::GameVersion &item){return(item.version_name == target_ver_str);});
	if(vid == patch_list.end())
	{
		wxMessageBox(string_format("Invalid patch option selection \"%s\"!",target_ver_str),"Error",wxICON_ERROR);
		return;
	}
	auto target_ver = *vid;
	patch_list.clear();
	patch_list.push_back(target_ver);

	// try patch
	if(SpellLaunch::PatchExe(spell_dir,spell_exe,patch_list,false,spell_bak))
	{
		wxMessageBox(SpellLaunch::m_last_error,"Error",wxICON_ERROR);
		return;
	}
	wxMessageBox("Done successfully!","Patching SPELCROS",wxICON_INFORMATION);

	// reload
	CheckExeVersion();
	ListSpellExecutables(spell_dir,chSpellExec);
	textOutput->Clear();
	FillModOptions();
}

// game patcher
void FormMain::OnPatchInfo(wxCommandEvent& event)
{
	auto path = GetExecutableDir() / "data" / "PATCH_NOTE_V1.30.txt";
	if(std::filesystem::exists(path))	
		EditFile(path, true);
}


// edit dosbox conf
void FormMain::OnEditDOSboxConf(wxCommandEvent& event)
{
	auto box_path = GetPathChoiceLastPath(chDOSboxPath);
	if(box_path.empty())
		return;		
	auto cmd = string_format("\"%s\" -printconf -noconsole",box_path);
	std::system(cmd.c_str());
	//auto path_file = std::filesystem::path(box_path).parent_path() / "stdout.txt";
	auto path_file = "stdout.txt";
	std::string conf_path;
	loadstr(path_file,conf_path);
	conf_path = trim_whites(conf_path);
	if(conf_path.empty())
		return;	
	EditFile(conf_path);
}

// show mod info
void FormMain::OnModInfo(wxCommandEvent& event)
{
	auto mod_path = GetPathChoiceLastPath(chModPath);
	if(mod_path.empty())
		return;
	auto path = std::filesystem::path(mod_path).parent_path() / "info" / "info.html";
	auto hinst = ShellExecute(NULL,L"open",path.wstring().c_str(),NULL,NULL,SW_SHOWNORMAL);
	if((int)hinst <= 32)
	{
		// failed
		wxMessageDialog dial(this,string_format("Cannot open mod info HTML file:\n%s:\n\nThe file is either not found or it is blocked by system setup (security setup). Try to open it manually from mod folder.",path),_("Opening help..."),wxICON_ERROR);
		dial.ShowModal();
	}
}

// on save/backup
void FormMain::OnBackupSave(wxCommandEvent& event)
{
	if(FindWindowById(wxID_FORM_SAVE_BACK))
		return;	

	auto mod_path = GetPathChoiceLastPath(chModPath);
	auto spell_path = GetPathChoiceLastPath(chSpellPath);
	if(spell_path.empty())
		return;

	form_save_back = new FormSaveBack(this,wxID_FORM_SAVE_BACK);
	if(!form_save_back)
		return;
		
	auto id = event.GetId();
	form_save_back->SetSpellPath(spell_path);
	form_save_back->SetBackup(id == wxID_MM_SAVE_ORIG || id == wxID_MM_SAVE_MOD);
	form_save_back->SetMod(id == wxID_MM_SAVE_MOD);
	form_save_back->SetModPath(mod_path);
	form_save_back->Show();
}

// on backup save WORKDIR
void FormMain::OnBackupSaveWD(wxCommandEvent& event)
{
	bool is_save = event.GetId() == wxID_MM_SAVE_WD_ORG || event.GetId() == wxID_MM_SAVE_WD_MOD || event.GetId() == wxID_BTN_SAVE_WD_ORIG || event.GetId() == wxID_BTN_SAVE_WD_MOD;
	bool is_mod = event.GetId() == wxID_MM_SAVE_WD_MOD || event.GetId() == wxID_MM_RESTORE_WD_MOD || event.GetId() == wxID_BTN_SAVE_WD_MOD || event.GetId() == wxID_BTN_RESTORE_WD_MOD;

	std::filesystem::path save_dir;
	if(is_mod)
	{
		auto mod_path = GetPathChoiceLastPath(chModPath);
		save_dir = std::filesystem::path(mod_path).parent_path() / "save";
	}
	else
	{
		auto spell_dir = GetPathChoiceLastPath(chSpellPath);
		if(spell_dir.empty())
			return;	
		save_dir = std::filesystem::path(spell_dir) / "SAVE";
	}

	auto src_path = save_dir / "WORKDIR";
	auto dest_path = save_dir / "WORKDIR_backup";
	if(!is_save)
		std::swap(src_path, dest_path);

	std::vector<std::string> names;
	fs_list_dir(dest_path, "*", true, true, &names);
		
	std::string info = "";
	if(is_save)
		info += "Making backup of Spellcross temporary save game WORKDIR.\n\n";
	else
		info += "Restoring backup of Spellcross temporary save game WORKDIR.\n\n";

	if(!std::filesystem::exists(save_dir) || !std::filesystem::exists(src_path))
	{
		info += string_format("Source savegame directory:\n  %s\ndoes not exist! ",save_dir);
		info += string_format("You may have wrong paths set? Or maybe no save was made yet?",save_dir);
		wxMessageDialog dial(this,info,"Backup of savegame ...",wxICON_ERROR);
		dial.ShowModal();
		return;
	}

	if(names.empty())
	{
		if(is_save)
			info += string_format("Current WORKDIR save game:\n  %s\nwith its content will be copied to backup location:\n  %s.",src_path,dest_path);
		else
			info += string_format("Backup WORKDIR save game/:\n  %s\nwith its content will be restored to location:\n  %s.",src_path,dest_path);
	}
	else
	{
		if(is_save)
			info += string_format("Existing backup of WORKDIR save game:\n  %s\nwith its content:\n",dest_path);
		else
			info += string_format("Existing WORKDIR save game:\n  %s\nwith its content:\n",dest_path);
		for(auto &item: names)
			info += string_format("  %s\n",item);
		if(is_save)
			info += string_format("will be removed and replaced by current save game WORKDIR:\n  %s.",src_path);
		else
			info += string_format("will be removed and replaced by backup of WORKDIR save game:\n  %s.",src_path);
	}

	wxMessageDialog dial(this,info,"Backup of savegame ...", wxYES_NO | wxICON_QUESTION);
	if(dial.ShowModal() != wxID_YES)
		return;

	// try remove old save
	if(std::filesystem::exists(dest_path))
	{
		if(fs_remove(dest_path, true))
		{
			// failed
			wxMessageDialog dial(this,string_format("Cannot remove old save directory:\n  %s\nPossibly sharing violation. Maybe you are currently viewing the save folder?",dest_path),"Backup of savegame ...",wxICON_ERROR);
			dial.ShowModal();
			return;
		}
	}

	// make or restore backup
	if(fs_copy(src_path, dest_path, std::filesystem::copy_options::recursive))
	{
		// failed
		wxMessageDialog dial(this,string_format("Cannot copy save directory:\n  %s\nto its new location:\n  %s\nPossibly sharing violation. Maybe you are currently viewing the save folder?",src_path,dest_path),"Backup of savegame ...",wxICON_ERROR);
		dial.ShowModal();
		return;
	}

	// ok
	{
		wxMessageDialog dial(this,string_format("Done!"),"Backup of savegame ...",wxICON_INFORMATION);
		dial.ShowModal();	
	}
}

// on save editor launch
void FormMain::OnSaveEdit(wxCommandEvent& event)
{
	if(FindWindowById(wxID_FORM_SAVE_EDIT))
		return;
	form_save_edit = new FormSaveEdit(this,wxID_FORM_SAVE_EDIT);
	if(!form_save_edit)
		return;		

	auto spell_dir = GetPathChoiceLastPath(chSpellPath);
	if(event.GetId() == wxID_MM_SAVE_EDIT_ORIG)
	{
		// original game data		
		if(spell_dir.empty())
		{
			wxMessageBox("Spellcross directory not selected!", "Error", wxICON_ERROR);
			return;
		}
		auto common_fs_path = std::filesystem::path(spell_dir) / "data" / "common.fs";
		if(!std::filesystem::exists(common_fs_path))
		{
			wxMessageBox(string_format("Spellcross COMMON.FS archive not found at path \"%s\"! Cannot continue.",common_fs_path),"Error",wxICON_ERROR);
			return;
		}
		form_save_edit->SetCommonPath(common_fs_path,false);
	}
	else
	{
		// modded game data
		auto mod_path = GetPathChoiceLastPath(chModPath);
		if(mod_path.empty())
		{
			wxMessageBox("Spellcross mod path not selected! Cannot run save edit for modded version without mod path.","Error",wxICON_ERROR);
			return;
		}
		
		form_save_edit->SetModPath(std::filesystem::path(mod_path).parent_path());
		
		SpellMod::Config mod_config;
		mod_config.allow_cd_mod = cbAllowCDmod->GetValue();
		mod_config.move_saves = cbModSaves->GetValue();
		mod_config.force_write = false;
		mod_config.mod_path = mod_path;
		mod_config.spell_dir = GetPathChoiceLastPath(chSpellPath);
		mod_config.spellcd_dir = GetPathChoiceLastPath(chSpellCdPath);
		mod_config.state_ini_path = std::filesystem::path(GetExecutableDir()) / str_mod_state_ini_none;
		
		SpellMod mod;
		//mod.SetConsoleOutCb(bind(&ProcTh::ConsoleStringCallback,this,std::placeholders::_1));
		mod.LoadDEF(mod_config);
		auto make_dir_path = mod.GetPath("MAKE");
		if(!make_dir_path)			
		{
			wxMessageBox(string_format("Spellcross mod MAKE directory for mod \"%s\" not defined! Cannot continue.",mod_path),"Error",wxICON_ERROR);
			return;
		}
		auto common_fs_path = make_dir_path->path / "common.fs";
		if(!std::filesystem::exists(common_fs_path))
		{
			wxMessageBox(string_format("Spellcross COMMON.FS archive not found at mod MAKE path \"%s\"! Make sure the mod was built before using modded save editor!\nSave editor will now use original game COMMON.FS in case selected mod does not produce modded version of COMMON.FS.",common_fs_path),"Warning",wxICON_WARNING);
			if(spell_dir.empty())
			{
				wxMessageBox("Spellcross directory not selected!","Error",wxICON_ERROR);
				return;
			}
			common_fs_path = std::filesystem::path(spell_dir) / "data" / "common.fs";
			if(!std::filesystem::exists(common_fs_path))
			{
				wxMessageBox(string_format("Spellcross COMMON.FS archive not found at path \"%s\"! Cannot continue.",common_fs_path),"Error",wxICON_ERROR);
				return;
			}
		}		
		form_save_edit->SetCommonPath(common_fs_path,true);
	}

	// set saves directory
	if(spell_dir.empty())
	{
		wxMessageBox("Spellcross directory not selected! Cannot continue.","Error",wxICON_ERROR);
		return;
	}
	auto save_dir = std::filesystem::path(spell_dir) / "SAVE";
	if(event.GetId() == wxID_MM_SAVE_EDIT_MOD && cbModSaves->GetValue())
	{
		auto mod_path = GetPathChoiceLastPath(chModPath);
		if(mod_path.empty())
		{
			wxMessageBox("Spellcross mod path not selected! Cannot run save edit for modded version without mod path.","Error",wxICON_ERROR);
			return;
		}
		save_dir = std::filesystem::path(mod_path).parent_path() / "save";
	}
	if(save_dir.empty() || !std::filesystem::exists(save_dir))
	{
		if(!std::filesystem::exists(save_dir))
		{
			wxMessageBox(string_format("Spellcross SAVE folder \"%s\" does not exit! Cannot continue.",save_dir),"Error",wxICON_ERROR);
			return;
		}
	}
	form_save_edit->SetSaveDir(save_dir);

	form_save_edit->Show();
}


// on units randomizer launch
void FormMain::OnUnitRandomizeConfig(wxCommandEvent& event)
{
	if(FindWindowById(wxID_FORM_UNIT_RAND))
		return;
		
	// modded game data
	auto mod_path = GetPathChoiceLastPath(chModPath);
	if(mod_path.empty())
	{
		wxMessageBox("Spellcross mod path not selected! Cannot run unit randomizer without mod path.","Error",wxICON_ERROR);
		return;
	}

	// get common path
	SpellMod::Config mod_config;
	mod_config.allow_cd_mod = cbAllowCDmod->GetValue();
	mod_config.move_saves = cbModSaves->GetValue();
	mod_config.force_write = false;
	mod_config.mod_path = mod_path;
	mod_config.spell_dir = GetPathChoiceLastPath(chSpellPath);
	mod_config.spellcd_dir = GetPathChoiceLastPath(chSpellCdPath);
	mod_config.state_ini_path = std::filesystem::path(GetExecutableDir()) / str_mod_state_ini_none;
	SpellMod mod;
	mod.LoadDEF(mod_config);
	auto make_dir_path = mod.GetPath("MAKE");
	if(!make_dir_path)
	{
		wxMessageBox(string_format("Spellcross mod MAKE directory for mod \"%s\" not defined! Cannot continue.",mod_path),"Error",wxICON_ERROR);
		return;
	}	
	auto common_fs_path = make_dir_path->path / "common.fs";
	if(!std::filesystem::exists(common_fs_path))
	{
		//auto spell_dir = GetPathChoiceLastPath(chSpellPath);
		common_fs_path = std::filesystem::path(mod_config.spell_dir) / "data" / "common.fs";
		if(!std::filesystem::exists(common_fs_path))
		{
			wxMessageBox(string_format("Spellcross COMMON.FS archive not found at path \"%s\"! Cannot continue.",common_fs_path),"Error",wxICON_ERROR);
			return;
		}
	}

	// set saves directory
	auto save_dir = std::filesystem::path(mod_config.spell_dir) / "SAVE" / "WORKDIR";
	if(cbModSaves->GetValue())
	{		
		auto mod_save_dir = std::filesystem::path(mod_config.mod_path).parent_path() / "save" / "WORKDIR";
		if(std::filesystem::exists(mod_save_dir))
			save_dir = mod_save_dir;
	}
	
	// make editor gui
	form_unit_rand = new FormUnitRand(this,m_randomizer,wxID_FORM_UNIT_RAND);
	if(!form_unit_rand)
		return;
	
	// pass data to gui
	if(form_unit_rand->SetData(common_fs_path, save_dir))
	{
		wxMessageBox(string_format("Running randomizer config failed with error: %s",form_unit_rand->m_last_error),"Error",wxICON_ERROR);
		delete form_unit_rand;
		return;
	}

	form_unit_rand->Show();
}

// on trees randomizer launch
void FormMain::OnTreesRandomizeConfig(wxCommandEvent& event)
{
	if(FindWindowById(wxID_FORM_TREES_RAND))
		return;

	// modded game data
	auto mod_path = GetPathChoiceLastPath(chModPath);
	if(mod_path.empty())
	{
		wxMessageBox("Spellcross mod path not selected! Cannot run trees randomizer without mod path.","Error",wxICON_ERROR);
		return;
	}

	// get common path
	SpellMod::Config mod_config;
	mod_config.allow_cd_mod = cbAllowCDmod->GetValue();
	mod_config.move_saves = cbModSaves->GetValue();
	mod_config.force_write = false;
	mod_config.mod_path = mod_path;
	mod_config.spell_dir = GetPathChoiceLastPath(chSpellPath);
	mod_config.spellcd_dir = GetPathChoiceLastPath(chSpellCdPath);
	mod_config.state_ini_path = std::filesystem::path(GetExecutableDir()) / str_mod_state_ini_none;
	SpellMod mod;
	mod.LoadDEF(mod_config);
	auto make_dir_path = mod.GetPath("MAKE");
	if(!make_dir_path)
	{
		wxMessageBox(string_format("Spellcross mod MAKE directory for mod \"%s\" not defined! Cannot proceed with trees randomzier.",mod_path),"Error",wxICON_ERROR);
		return;
	}
	
	// find terrains (and common.fs)
	std::vector<std::shared_ptr<FSarchive>> terrains;
	std::vector<std::string> terr_names = {"COMMON","T11","PUST","DEVAST"};
	for(auto &terr: terr_names)
	{	
		auto fs_name = string_format("%s.FS",terr);
		auto fs_path = make_dir_path->path / fs_name;
		if(!std::filesystem::exists(fs_path))
		{
			fs_path = std::filesystem::path(mod_config.spell_dir) / "data" / fs_name;
			if(!std::filesystem::exists(fs_path))
			{
				wxMessageBox(string_format("Spellcross %s archive not found at path \"%s\"! Cannot proceed with trees randomzier.",fs_name,fs_path),"Error",wxICON_ERROR);
				return;
			}
		}		

		std::shared_ptr<FSarchive> arch;
		try{
			arch = std::make_shared<FSarchive>(fs_path);
		}catch(const std::runtime_error& error) {
			wxMessageBox(string_format("Spellcross %s archive loading failed at path \"%s\"! Cannot proceed with trees randomzier.",fs_name,fs_path),"Error",wxICON_ERROR);
			return;
		}
		
		terrains.push_back(arch);
	}

	// make rules editor gui
	form_trees_rand = new FormTreeRand(this,wxID_FORM_TREES_RAND);
	if(!form_trees_rand)
		return;
	
	// set terrains
	if(form_trees_rand->SetTerrains(terrains, &m_tree_randomizer))
	{		
		wxMessageBox(string_format("Trees randomizer config initialization failed with error: %s",form_trees_rand->m_last_error),"Error",wxICON_ERROR);
		delete form_trees_rand;
		return;
	}

	// run it
	form_trees_rand->Show();
}


// make mod config from object config
SpellMod::Config ProcTh::MakeModConfig()
{
	SpellMod::Config mod_config;
	mod_config.randomize = m_config.unit_randomizer;
	mod_config.allow_cd_mod = m_config.allow_cd_mod;
	mod_config.move_saves = m_config.move_saves;
	mod_config.force_write = m_config.force_build;
	mod_config.mod_path = m_config.mod_path;
	mod_config.spell_dir = m_config.spell_dir;
	mod_config.spellcd_dir = m_config.spellcd_dir;
	mod_config.state_ini_path = m_config.state_ini_path;
	mod_config.options = m_config.options;
	mod_config.ver = m_config.ver;
	mod_config.rand_rules = m_config.randomize_rules;
	mod_config.trees_rand = m_config.trees_rand;
	mod_config.trees_rand_rules = m_config.trees_rand_rules;
	mod_config.no_night_vission = m_config.no_night_vission;
	mod_config.check_maps = m_config.check_maps;
	mod_config.prune_archives = m_config.prune_archives;
	mod_config.check_limits = m_config.check_limits;
	mod_config.save_map_names = m_config.save_map_names;

	return(mod_config);
}

// get saves path from current config
std::filesystem::path ProcTh::GetSavesPath(bool is_mod,bool after_swap)
{
	std::filesystem::path path;

	if(is_mod && m_config.move_saves && !after_swap)
	{
		// assume saves in mod folder
		if(m_config.mod_path.empty() || !std::filesystem::exists(m_config.mod_path))
			return(path);
		auto save_dir = m_config.mod_path.parent_path() / "save";
		if(std::filesystem::exists(save_dir))
			path = save_dir;
		return(path);		
	}

	// assume save in game directory
	if(m_config.spell_dir.empty())
		return(path);
	auto save_dir = m_config.spell_dir / "SAVE";
	if(std::filesystem::exists(save_dir))
		path = save_dir;
	return(path);
}

// get common.fs path from current config
std::filesystem::path ProcTh::GetCommonFsPath(bool is_mod, bool after_swap)
{
	std::filesystem::path path;

	if(is_mod && !after_swap)
	{
		// assume common.fs in mod make folder
		auto mod_config = MakeModConfig();

		SpellMod mod;
		if(mod.LoadDEF(mod_config))
			return(path);
		auto make_dir_path = mod.GetPath("MAKE");
		if(!make_dir_path)
			return(path);
		auto fs_path = make_dir_path->path / "common.fs";
		if(std::filesystem::exists(fs_path))
			path = fs_path;
		return(path);
	}

	// assume save in game directory
	if(m_config.spell_dir.empty())
		return(path);
	auto fs_path = m_config.spell_dir / "DATA" / "COMMON.FS";
	if(std::filesystem::exists(fs_path))
		path = fs_path;
	return(path);
}

// mod builder thread
ProcTh::ProcTh(wxFrame* parent,Params &config,ActionsList &actions)
{
	m_parent = parent;
	m_config = config;
	m_actions = actions;
}

// mod builder thread entry point
wxThread::ExitCode ProcTh::Entry()
{			
	SpellMod::Config mod_config = MakeModConfig();
	SpellMod mod;
		
	// register console output callback
	mod.SetConsoleOutCb(bind(&ProcTh::ConsoleStringCallback,this,std::placeholders::_1));
	
	// do stuff
	bool was_swap = false;
	bool was_mod = false;
	for(auto &action: m_actions)
	{		
		if(action == Action::BUILD)
		{
			SetStatusCallback("Building mod ...");
			if(mod.BuildMod(mod_config))
				break;
			was_mod = true;
		}
		
		if(action == Action::SWAP)
		{
			SetStatusCallback("Replacing game files ...");
			if(mod.SwapMod(mod_config))
				break;
			was_swap = true;
		}
		
		if(action == Action::RESTORE)
		{
			SetStatusCallback("Restoring game files ...");
			if(mod.RestoreMod(mod_config))
				break;
		}

		if(action == Action::RUN)
		{
			SetStatusCallback("Running game ...");
			if(SpellLaunch::RunGame(m_config.spell_dir, m_config.run_mode,bind(&ProcTh::ConsoleStringCallback,this,std::placeholders::_1)))
				break;
		}

		if(action == Action::SETUP)
		{
			SetStatusCallback("Running game SETUP ...");
			if(SpellLaunch::RunSetup(m_config.spell_dir,m_config.run_mode,bind(&ProcTh::ConsoleStringCallback,this,std::placeholders::_1)))
				break;
		}

		if(action == Action::CLEANUP)
		{
			SetStatusCallback("Cleanup mod state INI file ...");
			if(mod.CleanupMod(mod_config))
				break;
		}

		if(action == Action::CHECK_SAVE)
		{
			SetStatusCallback("Checking save games ...");
			ConsoleStringCallback("Checking save games consistency ... ");
			
			FormSaveCheck::Params par;
			par.saves_dir = GetSavesPath(was_mod, was_swap);
			par.common_fs_path = GetCommonFsPath(was_mod, was_swap);
			par.game_ver = m_config.ver;
			CheckSaves(par);			

			ConsoleStringCallback("done.\n");
		}

		mod.Clear();
	}
	
	// signalize we are done
	auto evt = new wxThreadEvent(wxEVT_THREAD,FormMain::wxID_PROC_THREAD);
	evt->SetInt(Event::DONE);
	auto handler = m_parent->GetEventHandler();
	handler->QueueEvent(evt);

	return(0);
}

// console output print callback
void ProcTh::ConsoleStringCallback(std::string info)
{
	auto evt = new wxThreadEvent(wxEVT_THREAD,FormMain::wxID_PROC_THREAD);
	evt->SetInt(Event::PRINT);
	evt->SetString(info);
	auto handler = m_parent->GetEventHandler();
	handler->QueueEvent(evt);
}

// console output clear callback
void ProcTh::ConsoleClearCallback()
{
	auto evt = new wxThreadEvent(wxEVT_THREAD,FormMain::wxID_PROC_THREAD);
	evt->SetInt(Event::CLEAR);
	auto handler = m_parent->GetEventHandler();
	handler->QueueEvent(evt);
}

// status bar callback
void ProcTh::SetStatusCallback(std::string info)
{
	auto evt = new wxThreadEvent(wxEVT_THREAD,FormMain::wxID_PROC_THREAD);
	evt->SetInt(Event::STATUS);
	evt->SetString(info);
	auto handler = m_parent->GetEventHandler();
	handler->QueueEvent(evt);
}

// dialog callback
int ProcTh::DialogCallback(std::string message, std::string title)
{
	auto evt = new wxThreadEvent(wxEVT_THREAD,FormMain::wxID_PROC_THREAD);
	evt->SetInt(Event::DIALOG);
	evt->SetString(message);
	
	std::atomic<int> res = -1;
	evt->SetPayload<std::atomic<int>*>(&res);
	auto handler = m_parent->GetEventHandler();
	handler->QueueEvent(evt);

	while(res < 0)
		Sleep(10);
	return(res);
}

// save check panel
int ProcTh::CheckSaves(FormSaveCheck::Params &par)
{
	auto evt = new wxThreadEvent(wxEVT_THREAD,FormMain::wxID_PROC_THREAD);
	evt->SetInt(Event::SAVE_CHECK);
	
	std::atomic<int> res = -1;			
	evt->SetPayload<std::pair<std::atomic<int>&,FormSaveCheck::Params&>>({res,par});
	auto handler = m_parent->GetEventHandler();
	handler->QueueEvent(evt);

	while(res < 0)
		Sleep(10);
	return(res);
}



// mod builder event
void FormMain::OnBuildModEvent(wxThreadEvent& event)
{
	auto what = event.GetInt();
	if(what == ProcTh::Event::DONE)
	{
		// processing done		
		FillModOptions();
		sbar->SetStatusText("Ready!");
		SetControlsState(false);
		// ###note: this is required to recover from DOSbox fullscreen mode
		Layout();
	}
	else if(what == ProcTh::Event::CLEAR)
	{
		// console print
		textOutput->Clear();
	}
	else if(what == ProcTh::Event::PRINT)
	{		
		// console print
		textOutput->AppendText(event.GetString());
	}
	else if(what == ProcTh::Event::STATUS)
	{
		// status bar
		sbar->SetStatusText(event.GetString());
	}
	else if(what == ProcTh::Event::DIALOG)
	{
		// dialog		
		FormDialog dlg(m_parent,event.GetString(),FormMain::wxID_FORM_DIALOG,"Checking save games...");
		auto res = event.GetPayload<std::atomic<int>*>();
		res->store(dlg.ShowModal());
	}
	else if(what == ProcTh::Event::SAVE_CHECK)
	{
		// save check		
		auto payload = event.GetPayload<std::pair<std::atomic<int>&,FormSaveCheck::Params&>>();		
		FormSaveCheck dlg(this,payload.second,FormMain::wxID_FORM_SAVE_CHECK);
		if(!payload.second.result)
		{
			// nothing to do
			payload.first.store(1);
			return;
		}
		payload.first.store(dlg.ShowModal());
	}

}

// start processing thread
void FormMain::StartProcTh(ProcTh::Params &params,ProcTh::ActionsList actions)
{
	// process mod
	m_th_proc = new ProcTh(this,params,actions);
	if(m_th_proc->Create() != wxTHREAD_NO_ERROR)
	{
		wxMessageBox(_("Couldn't create processing thread!"));
		return;
	}
	if(m_th_proc->Run() != wxTHREAD_NO_ERROR)
	{
		wxMessageBox(_("Couldn't run thread!"));
		return;
	}
}


// enables/disables controls during async operations
void FormMain::SetControlsState(bool busy)
{
	std::vector<int> list = {
		wxID_MM,
		wxID_MM_MOD_PATH,
		wxID_MM_SPELL_PATH,
		wxID_MM_SPELLCD_PATH,
		wxID_MM_DOSBOX_PATH,
		wxID_MM_EXIT,
		wxID_MM_INSTALL,
		wxID_MM_PATCH,
		wxID_MM_EDIT_SPELLCFG,
		wxID_MM_EDIT_DOSBOX_CFG,
		wxID_MM_RUN_SETUPBAT,
		wxID_MM_MOD_INFO,
		wxID_MM_MOD_BUILD,
		wxID_MM_MOD_BUILD_FORCE,
		wxID_MM_MOD_BUILD_NO_CHECK,
		wxID_MM_MOD_BUILD_SWAP,
		wxID_MM_MOD_RESTORE,
		wxID_MM_MOD_CLEAN,
		wxID_MM_MOD_OPT_CHECK_ARCH,
		wxID_MM_MOD_OPT_PRUNE_ARCH,
		wxID_MM_EDIT_MOD_DEF,
		wxID_MM_CFG_RANDOMIZER,
		wxID_MM_CFG_TREES_RAND,
		wxID_MM_SAVE_WD_ORG,
		wxID_MM_RESTORE_WD_ORG,
		wxID_MM_SAVE_CHECK_ORIG,
		wxID_MM_SAVE_ORIG,
		wxID_MM_SAVE_EDIT_ORIG,
		wxID_MM_SAVE_WD_MOD,
		wxID_MM_RESTORE_WD_MOD,
		wxID_MM_SAVE_CHECK_MOD,
		wxID_MM_SAVE_MOD,
		wxID_MM_SAVE_EDIT_MOD,
		wxID_MM_AUTO_CHECK_SAVE,
		wxID_MM_BUILD_LAUNCH,
		wxID_MM_RUN_ORIG,
		wxID_MM_RUN_MOD,
		wxID_MM_HELP,
		wxID_MM_ABOUT,
		wxID_SBAR,
		wxID_CH_SPELL_PATH,
		wxID_BTN_SPELL_PATH,
		wxID_CH_SPELL_EXE,
		wxID_CH_SPELLCD_PATH,
		wxID_BTN_SPELLCD_PATH,
		wxID_CH_CD_LETTER,
		wxID_TXT_GAME_ENG_VER,
		wxID_CH_DOSBOX_PATH,
		wxID_BTN_DB_PATH,
		wxID_CB_NO_AUTOEXEC,
		wxID_CB_FULLSCREEN,
		wxID_CH_RUN_MODE,
		wxID_CH_MOD_PATH,
		wxID_BTN_MOD_PATH,
		wxID_PG_MOD_OPTS,
		wxID_CB_ALLOW_CD_MOD,
		wxID_CB_MOD_SAVES,
		wxID_CB_NO_NIGHT,
		wxID_CB_TREES_RAND,
		wxID_CH_RAND_MODE,
		wxID_TEXT_OUTPUT,
		wxID_BTN_RUN_ORIG,
		wxID_BTN_SAVE_WD_ORIG,
		wxID_BTN_RESTORE_WD_ORIG,
		wxID_BTN_MOD_INFO,
		wxID_BTN_SAVE_WD_MOD,
		wxID_BTN_RESTORE_WD_MOD,
		wxID_BTN_RUN_MOD,
	};	
	std::vector<int> exclude_list ={
		wxID_MM_HELP,
		wxID_MM_ABOUT,		
		wxID_TEXT_OUTPUT
	};	

	for(auto &id: list)
	{
		if(std::find(exclude_list.begin(),exclude_list.end(),id) != exclude_list.end())
			continue;
		auto item = FindItem(id);
		if(item)
		{
			item->Enable(!busy);
			continue;
		}
		auto mitem = mMenu->FindItem(id);
		if(mitem)
		{
			mitem->Enable(!busy);
			continue;
		}
	}
}

// load options from mod ini file
int FormMain::LoadOptionsIni(std::vector<SpellModOption> &options)
{
	auto mod_path = GetPathChoiceLastPath(chModPath);
	auto ini_path = std::filesystem::path(mod_path).parent_path() / "options.ini";
	SpellMod::LoadOptionsIni(ini_path,options);
	return(0);
}

// save current options to ini file
int FormMain::SaveOptionsIni()
{
	auto mod_path = GetPathChoiceLastPath(chModPath);
	auto ini_path = std::filesystem::path(mod_path).parent_path() / "options.ini";
	SpellMod::MakeOptionsIni(ini_path,m_mod_options);
	return(0);
}

// change exe
void FormMain::OnChangeExe(wxCommandEvent& event)
{
	CheckExeVersion();
}

// cleanup mod
void FormMain::OnCleanupMod(wxCommandEvent& event)
{
	std::string info;
	info += "Cleanup mod operation is LAST RESORT solution when Restore mod fails!\n";
	info += "This operation will cleanup mod state INI file that contains information which archives (and save games) are modified and where the originals are located.\n";
	info += "It will very likely lead to inconsistent game files and possible loss of save games when those were moved along with the archives. You might need to manually restore them after this operation!\n\n";
	info += "Before you try this operation, make sure the Restore Mod operation is not failing e.g. because of file sharing violations like when you are currently viewing content of some of the game files or folders that needs to be moved!";
	wxMessageDialog dial(this,info,_("Cleanup Mod State?"),wxYES_NO | wxNO_DEFAULT | wxICON_EXCLAMATION);
	if(dial.ShowModal() != wxID_YES)
		return;

	// load setup
	ProcTh::Params config;
	config.state_ini_path = std::filesystem::path(GetExecutableDir()) / str_mod_state_ini_none;

	// what to do?
	ProcTh::ActionsList actions;
	actions.push_back(ProcTh::Action::CLEANUP);

	// run mod async
	SetControlsState(true);
	StartProcTh(config,actions);
}

// get current setup for processing thread
ProcTh::Params FormMain::GetProcThParams()
{
	ProcTh::Params config;
	config.mod_path = GetPathChoiceLastPath(chModPath);
	config.spell_dir = GetPathChoiceLastPath(chSpellPath);
	config.spellcd_dir = GetPathChoiceLastPath(chSpellCdPath);
	config.allow_cd_mod = cbAllowCDmod->GetValue();
	config.unit_randomizer = (SpellMod::RandomizerMode)chRandomizeMode->GetSelection();
	config.randomize_rules = m_randomizer;
	config.move_saves = cbModSaves->GetValue();
	config.trees_rand = cbTreesRand->GetValue();
	config.trees_rand_rules = m_tree_randomizer;
	config.state_ini_path = std::filesystem::path(GetExecutableDir()) / str_mod_state_ini_none;
	config.run_mode = chRunMode->GetStringSelection();
	config.force_build = false;
	config.options = m_mod_options;
	config.ver = CheckExeVersion();
	config.check_saves = GetMenuBar()->FindItem(wxID_MM_AUTO_CHECK_SAVE)->IsChecked();
	config.no_night_vission = cbNoNight->GetValue();
	config.check_maps = true;
	config.check_limits = mmModOptCheckLimits->IsChecked();
	config.prune_archives = mmModOptPruneArch->IsChecked();
	config.save_map_names.clear();

	return(config);
}

// build mod
void FormMain::OnBuildMod(wxCommandEvent& event)
{
	auto evt_id = event.GetId();
	textOutput->Clear();

	// load setup
	ProcTh::Params config = GetProcThParams();
	config.force_build = evt_id == wxID_MM_MOD_BUILD_FORCE;
	if(config.ver.engine_ver == SpellLaunch::EngineVersion::NONE)
	{
		wxMessageBox("Unrecognized game engine version! Maybe wrong path selection?","Error",wxICON_ERROR);
		return;
	}
	if(evt_id == wxID_MM_MOD_BUILD_NO_CHECK)
	{
		// no checking mode
		config.check_limits = false;
		config.prune_archives = false;
		config.check_maps = false;
	}
		
	if(config.mod_path.empty())
		return;
	if(config.spell_dir.empty())
		return;

	// store mod options state
	SaveOptionsIni();

	// try load visited maps from save(s)
	std::vector<std::string> save_list;
	if(m_tree_randomizer.m_exclude_autosave)
		save_list = {"WORKDIR"};
	if(m_tree_randomizer.m_exclude_all_saves)
		save_list = {};
	std::vector<std::string> map_names;
	if((m_tree_randomizer.m_exclude_autosave || m_tree_randomizer.m_exclude_all_saves) 
		&& !GetSavesVisitedMaps(config, save_list, map_names))
		config.save_map_names = map_names;
	
	// what to do?
	ProcTh::ActionsList actions;
	
	if(evt_id == wxID_MM_MOD_BUILD || evt_id == wxID_MM_MOD_BUILD_FORCE || evt_id == wxID_MM_MOD_BUILD_NO_CHECK)
	{
		actions.push_back(ProcTh::Action::BUILD);
		/*if(config.check_saves)
			actions.push_back(ProcTh::Action::CHECK_SAVE);*/
	}
	else if(evt_id == wxID_MM_MOD_BUILD_SWAP)
	{
		actions.push_back(ProcTh::Action::BUILD);
		if(config.check_saves)
			actions.push_back(ProcTh::Action::CHECK_SAVE);
		actions.push_back(ProcTh::Action::SWAP);		
	}
	else if(evt_id == wxID_MM_MOD_RESTORE)
		actions.push_back(ProcTh::Action::RESTORE);
	else
		return;

	SetControlsState(true);

	// run mod async
	StartProcTh(config, actions);	
}

// run saves consistency check
void FormMain::OnSaveCheck(wxCommandEvent& event)
{
	auto evt_id = event.GetId();
	bool is_mod = evt_id == wxID_MM_SAVE_CHECK_MOD;

	textOutput->Clear();

	// load setup
	ProcTh::Params config = GetProcThParams();

	if(is_mod && config.mod_path.empty())
	{
		wxMessageBox("Mod path not defined!","Checking save games consistency...",wxICON_ERROR);
		return;
	}
	if(!is_mod && config.spell_dir.empty())
	{
		wxMessageBox("Spellcross path not defined!","Checking save games consistency...",wxICON_ERROR);
		return;
	}
	
	// what to do?
	ProcTh::ActionsList actions;
	if(is_mod)
		actions.push_back(ProcTh::Action::BUILD);
	actions.push_back(ProcTh::Action::CHECK_SAVE);
	
	SetControlsState(true);

	// run mod async
	StartProcTh(config,actions);
}

// on build lanch files
void FormMain::OnBuildLaunchFiles(wxCommandEvent& event)
{
	MakeSpellLaunchFiles();
}

// on run game
void FormMain::OnRunGame(wxCommandEvent& event)
{		
	auto evt_id = event.GetId();
	textOutput->Clear();

	// load setup
	ProcTh::Params config = GetProcThParams();	
	if(config.ver.engine_ver == SpellLaunch::EngineVersion::NONE)
	{
		wxMessageBox("Unrecognized game engine version! Maybe wrong path selection?", "Error",wxICON_ERROR);
		return;
	}

	// store mod options state
	SaveOptionsIni();

	// first make launch files
	MakeSpellLaunchFiles();
	
	if(config.run_mode.empty())
		return;
	if(config.spell_dir.empty())
		return;

	// try load visited maps from save(s)
	std::vector<std::string> save_list;
	if(m_tree_randomizer.m_exclude_autosave)
		save_list = {"WORKDIR"};
	if(m_tree_randomizer.m_exclude_all_saves)
		save_list = {};
	std::vector<std::string> map_names;
	if((m_tree_randomizer.m_exclude_autosave || m_tree_randomizer.m_exclude_all_saves) 
		&& !GetSavesVisitedMaps(config, save_list, map_names))
		config.save_map_names = map_names;

	// do mod before run?
	ProcTh::ActionsList actions;	
	if(evt_id == wxID_BTN_RUN_MOD || evt_id == wxID_MM_RUN_MOD)
	{
		// mod: build and swap first
		actions.push_back(ProcTh::Action::BUILD);
		if(config.check_saves)
			actions.push_back(ProcTh::Action::CHECK_SAVE);
		actions.push_back(ProcTh::Action::SWAP);
	}
	else
	{
		// original: restore original
		actions.push_back(ProcTh::Action::RESTORE);
	}
	
	// always run
	actions.push_back(ProcTh::Action::RUN);

	// restore original if modified
	if(evt_id == wxID_BTN_RUN_MOD || evt_id == wxID_MM_RUN_MOD)
		actions.push_back(ProcTh::Action::RESTORE);

	SetControlsState(true);

	// run game async
	StartProcTh(config,actions);
}

// change mod save sourcefolder
void FormMain::OnModSaveSource(wxCommandEvent& event)
{
	FillModOptions();
}

// on run game setup
void FormMain::OnRunGameSetup(wxCommandEvent& event)
{
	textOutput->Clear();

	// load setup
	ProcTh::Params config;
	config.spell_dir = GetPathChoiceLastPath(chSpellPath);
	config.run_mode = chRunMode->GetStringSelection();

	// first make launch files
	MakeSpellLaunchFiles();

	if(config.run_mode.empty())
		return;
	if(config.spell_dir.empty())
		return;

	// run setup
	ProcTh::ActionsList actions;
	actions.push_back(ProcTh::Action::SETUP);
	
	SetControlsState(true);

	// run game async
	StartProcTh(config,actions);
}


// check if currently selected mod has save in its folder
bool FormMain::CheckModSaves()
{
	auto mod_path = GetPathChoiceLastPath(chModPath);
	if(mod_path.empty())
		return(false);	
	auto save_dir = std::filesystem::path(mod_path).parent_path() / "save";
	return(SpellSave::CheckSaves(save_dir));
}


void FormMain::ConsoleBuffer(std::string str)
{
	m_console_buffer.push_back(str);
}
// clear mod options
void FormMain::ClearModOptions()
{
	pgModOptions->Clear();
	m_console_buffer.clear();
	m_mod_options.clear();
}
// fill mod options prop grid
void FormMain::FillModOptions()
{
	LogFile::Write("FillModOptions():\n");
	LogFile::SetIndent(+1);
	
	// mod options
	SpellMod::Config mod_config;
	mod_config.allow_cd_mod = cbAllowCDmod->GetValue();
	mod_config.move_saves = cbModSaves->GetValue();
	mod_config.force_write = false;
	mod_config.mod_path = GetPathChoiceLastPath(chModPath);
	mod_config.spell_dir = GetPathChoiceLastPath(chSpellPath);
	mod_config.spellcd_dir = GetPathChoiceLastPath(chSpellCdPath);
	mod_config.state_ini_path = GetExecutableDir() / str_mod_state_ini_none;
	mod_config.ver = CheckExeVersion();
	if(mod_config.ver.engine_ver == SpellLaunch::EngineVersion::NONE)
	{
		//wxMessageBox("Unrecognized game engine version! Maybe wrong path selection?","Error",wxICON_ERROR);
		LogFile::Write(" - error: invalid EXE version?\n");
		LogFile::SetIndent(-1);
		return;
	}

	// old options
	auto options = m_mod_options;

	ClearModOptions();
	if(mod_config.mod_path.empty())
	{
		LogFile::Write(" - no mod path\n");
		LogFile::SetIndent(-1);
		return;
	}

	// parse mod DEF file
	m_console_buffer.clear();
	SpellMod mod;
	mod.SetConsoleOutCb(bind(&FormMain::ConsoleBuffer,this,std::placeholders::_1));
	if(mod.LoadDEF(mod_config))
	{
		m_mod_options = options;
		textOutput->Clear();
		for(auto &line: m_console_buffer)
			textOutput->AppendText(line);
		LogFile::Write("failed\n");
		LogFile::SetIndent(-1);
		return;
	}

	// assign existing option values to new parsed options
	for(auto &opt: options)
	{
		auto oo = mod.GetOption(opt.label);
		if(!oo)
			continue;
		oo->value = opt.value;
	}
	
	LogFile::Write(" - loading option INI file ... ");
	LoadOptionsIni(mod.m_options);
	LogFile::Write("done\n");

	// try load default last game level from WORKDIR save
	std::filesystem::path save_file = mod_config.spell_dir / "save" / "workdir" / "big_map.sav";
	if(mod_config.move_saves)
	{
		// mod saves
		save_file = mod_config.mod_path.parent_path() / "save" / "workdir" / "big_map.sav";
	}
	if(std::filesystem::exists(save_file))
	{		
		// try load save
		LogFile::Write(" - loading WORKDIR save:\n");
		SpellSaveBigMap save;
		if(!save.Load(save_file))
		{
			int level = save.bigmap.level;
			auto level_var = mod.GetOption("LEVEL");
			if(level_var && level >= level_var->min_value && level <= level_var->max_value)
				level_var->value = level;
		}		
		
	}
	
	// make local copy of options
	m_mod_options = mod.m_options;

	// fill options
	pgModOptions->Freeze();
	pgModOptions->Clear();
	for(auto &opt: m_mod_options)
	{		
		if(opt.isEnum())
			pgModOptions->Append(new wxEnumPropertyExt(opt.description,wxT(""),MapToPGenumChoices(opt.GetEnumMap()),&opt.value));
		else
			pgModOptions->Append(new wxIntPropertyExt(opt.description,wxT(""),&opt.value));
	}
	pgModOptions->Thaw();
	pgModOptions->FitColumns();
	//pgModOptions->SetAutoLayout(true);
	setPGsize(pgModOptions,7,4);
	Layout();

	LogFile::Write(" - done\n");
	LogFile::SetIndent(-1);
}
// edit mod options
void FormMain::OnModOptionChange(wxPropertyGridEvent& event)
{
	auto pgrid = (wxPropertyGrid*)event.GetEventObject();
	if(!pgrid)
		return;
	auto prop = event.GetProperty();
	auto obj = (wxPGobj*)prop->GetClientObject();
	if(obj)
	{
		obj->Update();
	}
}

// load save in using current config paths
int FormMain::GetSaveStuff(ProcTh::Params &mod_config,SpellSave::Save &save,std::string save_name)
{
	// make desired save dir path
	std::filesystem::path save_dir = mod_config.spell_dir / "save" / save_name;
	if(mod_config.move_saves)
		save_dir = mod_config.mod_path.parent_path() / "save" / save_name;
	if(!std::filesystem::exists(save_dir))
		return(1);
	
	// try load save
	if(SpellSave::LoadSave(save_dir,save,false))
		return(1);
	return(0);
}

// load save in using current config paths
int FormMain::GetSavesVisitedMaps(ProcTh::Params &mod_config,std::vector<std::string> &save_names, std::vector<std::string> &map_names)
{
	map_names.clear();

	// make desired save dir path
	std::filesystem::path save_dir = mod_config.spell_dir / "save";
	if(mod_config.move_saves)
		save_dir = mod_config.mod_path.parent_path() / "save";
	if(!std::filesystem::exists(save_dir))
		return(1);

	if(save_names.empty())
	{
		// by default list all saves
		save_names.push_back("WORKDIR");
		for(int k = 0; k <= 8; k++)
			save_names.push_back(string_format("SAVE%04d",k));		
	}

	// for each save
	for(auto &name: save_names)
	{
		SpellSave::Save save;
		auto path = save_dir / name;
		if(std::filesystem::exists(path) && SpellSave::LoadSave(path,save))
			return(1);
		map_names.insert(map_names.end(), save.map_names.begin(), save.map_names.end());
	}

	// make uniques
    std::set<std::string> s(map_names.begin(), map_names.end());
    std::vector<std::string> unique_vec(s.begin(), s.end());
	map_names.assign(s.begin(), s.end());
	
	return(0);
}



// load file to editor
void FormMain::EditFile(std::filesystem::path path, bool is_utf8)
{
	if(FindWindowById(wxID_FORM_EDIT))
		return;
	if(!std::filesystem::exists(path))
	{
		wxMessageDialog dial(this,string_format("File \"%s\" does not exist?",path),_("Edit file..."),wxOK | wxICON_INFORMATION);
		dial.ShowModal();
		return;
	}
	form_edit = new FormEdit(this,wxID_FORM_EDIT);
	if(!form_edit)
		return;
	form_edit->SetPath(path, is_utf8);
	form_edit->Show();
}

// try load path choices from ini
void FormMain::FillChoicePaths(wxChoice* choice,CSimpleIniA *ini, std::string section, std::string key)
{
    choice->Freeze();
    choice->Clear();
    for(int k = 0; k < 10; k++)
    {
        auto hkey = key;
        if(k)
            hkey = string_format("%s<%d>",key, k);
        auto path = ini->GetValue(section.c_str(),hkey.c_str());
        if(path && strlen(path))
            choice->Append(path);
    }
	choice->Append(str_choice_no_select);
	choice->Append(str_choice_browse);
    choice->Thaw();

    auto path = ini->GetValue(section.c_str(), key.c_str());
    if(path && strlen(path))
        choice->Select(0);
    else
        choice->SetStringSelection(str_choice_no_select);

    ChoiceCheckPaths(choice);
}

// save path choice to ini
void FormMain::SaveChoicePaths(wxChoice* choice,CSimpleIniA* ini,std::string section,std::string key,std::string comment)
{
    // remove rubbish
    ChoiceCheckPaths(choice);

    // make list of unique paths
    std::vector<std::wstring> list;
	if(choice->GetStringSelection() == str_choice_no_select)
		list.push_back(L"");
    for(auto& item: choice->GetStrings())
    {
        if(item == str_choice_browse || item == str_choice_no_select)
            continue;
        list.push_back(item.ToStdWstring());
    }

    // store selection and history
    for(int id = 0; id < 10; id++)
    {
        auto hkey = key;
        const char *com = NULL;
		if(!id)
			com = comment.c_str();
		if(id)
            hkey = string_format("%s<%d>",key,id);
        if(id < list.size())
            ini->SetValue(section.c_str(), hkey.c_str(),wstring2string(list[id]).c_str(),com);
        else
            ini->SetValue(section.c_str(),hkey.c_str(),"",com);
    }
}

// look for 
void FormMain::ListSpellExecutables(std::filesystem::path spell_dir, wxChoice* choice)
{
	auto last_sel = choice->GetStringSelection();
	choice->Freeze();
	choice->Clear();
	if(std::filesystem::exists(spell_dir))
	{
		for(const auto& entry: std::filesystem::directory_iterator(spell_dir))
		{
			auto item = entry.path();
			if(entry.is_directory())
				continue;
			auto name = item.filename().string();
			name = toupper(name);
			if(!wildcmp("*.EXE",name.c_str()))
				continue; // skip non EXE
			if(name == "DOS4GW.EXE" || name == "INSTALUJ.EXE" || name == "INSTALL.EXE" || name == "INSTALL95.EXE" || name == "SETUP.EXE")
				continue; // skip known invalid names
			if(name.size() > 12)
				continue; // skip long names
			choice->Append(name);
		}
	}
	if(!choice->GetCount())
		choice->Append(str_choice_none);
	choice->Thaw();
	if(!choice->SetStringSelection(last_sel))
		choice->Select(0);
}

// check game exe version
SpellLaunch::GameVersion FormMain::CheckExeVersion()
{
	LogFile::Write("Check EXE version ... ");

	auto spell_dir = GetPathChoiceLastPath(chSpellPath);
	auto spell_exe = chSpellExec->GetStringSelection();
	SpellLaunch::GameVersion ver;
	SpellLaunch::GameEngineVersion(spell_dir, spell_exe.ToStdString(),ver);
	txtGameEngVersion->SetValue(ver.version_name);

	auto txt_w = txtGameEngVersion->GetTextExtent(ver.version_name);
	auto txt_sz = txtGameEngVersion->GetSizeFromTextSize(txt_w);
	txtGameEngVersion->SetMinSize(txt_sz);
	txtGameEngVersion->GetParent()->Layout();
	
	txtPatchDesr->SetValue(ver.description);
	
	LogFile::Write("done\n");

	return(ver);
}

// check listed paths (remove duplicates, non-existent, move selected to top)
void FormMain::ChoiceCheckPaths(wxChoice *choice)
{
    auto path = choice->GetStringSelection().ToStdString();
    if(path == str_choice_browse || path == str_choice_no_select)
        choice->Select(-1);

    // make list of unique paths
    std::vector<std::wstring> list;
    for(auto &item: choice->GetStrings())
    {
        if(item == str_choice_browse || item == str_choice_no_select)
            continue;
        if(!std::filesystem::exists(std::filesystem::path(item.ToStdWstring())))
            continue;
        if(std::find(list.begin(), list.end(), item) != list.end())
            continue;
        list.push_back(item.ToStdWstring());
    }

    // refill list
    choice->Freeze();
    choice->Clear();
    for(auto &item: list)
        choice->Append(item);
	choice->Append(str_choice_no_select);
	choice->Append(str_choice_browse);
    choice->Thaw();
    if(path == str_choice_no_select)
		choice->SetStringSelection(str_choice_no_select);
	else if(choice->SetStringSelection(path))
    {
        // make sure selected path is first
        choice->Delete(choice->GetSelection());
        choice->Insert(path, 0);
        choice->Select(0);
    }
    else
		choice->SetStringSelection(str_choice_no_select);
}

// get first valid path of choice path selector or deftaul if none found
std::wstring FormMain::GetPathChoiceLastPath(wxChoice *choice, std::wstring default_path)
{
	if(!choice || choice->GetCount() < 3 || choice->GetStringSelection() == str_choice_no_select)
		return(default_path);
	return(choice->GetString(0).ToStdWstring());
}

// on change spellcross path
void FormMain::OnSelectSpellPath(wxCommandEvent& event)
{    
    auto id = event.GetId();
    auto choice = (wxChoice*)FindItem(id);
	if(id == wxID_BTN_SPELL_PATH || id == wxID_MM_SPELL_PATH)
		choice = chSpellPath;
	if(id == wxID_BTN_SPELLCD_PATH || id == wxID_MM_SPELLCD_PATH)
		choice = chSpellCdPath;
    if(choice->GetStringSelection() == str_choice_browse || id == wxID_BTN_SPELLCD_PATH || id == wxID_BTN_SPELL_PATH || id == wxID_MM_SPELL_PATH || id == wxID_MM_SPELLCD_PATH)
    {
        // browse new path
		auto def_path = GetPathChoiceLastPath(choice);
        auto title = (id == wxID_CH_SPELLCD_PATH || id == wxID_BTN_SPELLCD_PATH || id == wxID_MM_SPELLCD_PATH)?"Select Spellcross CD folder":"Select Spellcross installation folder";
        wxDirDialog saveDirDialog(this,title,def_path,wxDD_DIR_MUST_EXIST);
        if(saveDirDialog.ShowModal() == wxID_CANCEL)
            return;        
        choice->Insert(saveDirDialog.GetPath(),0);
        choice->Select(0);
    }
    // check validity
    ChoiceCheckPaths(choice);

	// find executables
	auto spell_dir = GetPathChoiceLastPath(chSpellPath);
	ListSpellExecutables(spell_dir, chSpellExec);
	OnChangeExe(event);
}

// on change DOSbox path
void FormMain::OnSelectDOSboxPath(wxCommandEvent& event)
{
    auto id = event.GetId();
    auto choice = chDOSboxPath;
    if(choice->GetStringSelection() == str_choice_browse || id == wxID_BTN_DB_PATH || id == wxID_MM_DOSBOX_PATH)
    {
        // browse new path
		auto def_path = GetPathChoiceLastPath(choice);
		auto dir = std::filesystem::path(def_path).parent_path().wstring();
		auto name = std::filesystem::path(def_path).filename().wstring();
        wxFileDialog openFileDialog(this,"Select DOSbox executable path",dir,name,"DOSbox executable (*.exe)|*.exe",
            wxFD_OPEN|wxFD_FILE_MUST_EXIST);
        if(openFileDialog.ShowModal() == wxID_CANCEL)
            return;        
        choice->Insert(openFileDialog.GetPath(),0);
        choice->Select(0);
    }
    // check validity
    ChoiceCheckPaths(choice);
}

// on change DOSbox path
void FormMain::OnSelectModPath(wxCommandEvent& event)
{
    auto id = event.GetId();
    auto choice = chModPath;
    if(choice->GetStringSelection() == str_choice_browse || id == wxID_BTN_MOD_PATH || id == wxID_MM_MOD_PATH)
    {
        // browse new path
		auto def_path = GetPathChoiceLastPath(choice);
		auto dir = std::filesystem::path(def_path).parent_path().wstring();
		auto name = std::filesystem::path(def_path).filename().wstring();
        wxFileDialog openFileDialog(this,"Select mod path",dir,name,"Spellcross mod path (*.def)|*.def",
            wxFD_OPEN|wxFD_FILE_MUST_EXIST);
        if(openFileDialog.ShowModal() == wxID_CANCEL)
            return;
        choice->Insert(openFileDialog.GetPath(),0);
        choice->Select(0);
    }
	ClearModOptions();

    // check validity
    ChoiceCheckPaths(choice);
	
	// auto select move save option
	if(CheckModSaves())
		cbModSaves->SetValue(true);

	// fill mod options	
	FillModOptions();
}


// make all game launch files using current GUI setup
void FormMain::MakeSpellLaunchFiles()
{	
	sbar->SetStatusText("Building launch files ...");

	textOutput->AppendText("Making launch files...\n");
	
	auto spell_dir = GetPathChoiceLastPath(chSpellPath);
	auto spellcd_dir = GetPathChoiceLastPath(chSpellCdPath);
	auto dosbox_path = GetPathChoiceLastPath(chDOSboxPath);
	auto drive = chVirtCD->GetStringSelection().ToStdString();
	auto spell_exe = chSpellExec->GetStringSelection();
	auto fullscreen = cbFullscreen->GetValue();
	auto no_autoexec = cbNoAutoexec->GetValue();
	auto run_mode = chRunMode->GetStringSelection();
	bool is_dosbox = run_mode == "DOSbox";
	
	if(spell_dir.empty())
	{
		textOutput->AppendText(" - failed! Missing Spellcross directory path.\n");
		sbar->SetStatusText("Ready!");
		return;
	}
	if(is_dosbox && dosbox_path.empty())
	{
		textOutput->AppendText(" - failed! Missing DOSbox path.\n");
		sbar->SetStatusText("Ready!");
		return;
	}
	if(spell_exe == str_choice_none)
	{
		textOutput->AppendText(" - failed! Missing Spellcross executable name.\n");
		sbar->SetStatusText("Ready!");
		return;
	}
	
	// make CD drive select file
	textOutput->AppendText(" - making SPELCROS.CD file\n");
	SpellLaunch::MakeSpellCD(spell_dir,drive);
	
	if(!dosbox_path.empty())
	{
		// make batch files to be run inside DOSbox
		textOutput->AppendText(" - making box_exec.bat file\n");
		SpellLaunch::MakeSpellDOSboxSetupBat(spell_dir);
		textOutput->AppendText(" - making box_setup.bat file\n");
		SpellLaunch::MakeSpellDOSboxExecBat(spell_dir, spellcd_dir, drive, spell_exe.ToStdString());
	
		// make batch files to run DOSbox
		textOutput->AppendText(" - making run_DOXbox.bat file\n");
		SpellLaunch::MakeSpellDOSboxRunBat(spell_dir, dosbox_path, no_autoexec, fullscreen);
		textOutput->AppendText(" - making setup_DOXbox.bat file\n");
		SpellLaunch::MakeSpellDOSboxRunSetupBat(spell_dir, dosbox_path);
	}

	// make Win32 launch batch
	textOutput->AppendText(" - making run_Win32.bat file\n");
	SpellLaunch::MakeSpellWin32RunBat(spell_dir, spellcd_dir, drive, spell_exe.ToStdString());
	
	textOutput->AppendText(" - all done!\n");

	sbar->SetStatusText("Ready!");
}



