//=============================================================================
// Collection of useful extensions to wxWidgets that I miss.
// 
// This code is part of Spellcross Map Editor project.
// (c) 2021-2026, Stanislav Maslan, s.maslan@seznam.cz
// url: https://github.com/smaslan/spellcross-map-edit
// Distributed under MIT license, https://opensource.org/licenses/MIT.
//=============================================================================
#pragma once

#include <wx/listctrl.h>
#include <wx/treectrl.h>
#include <wx/dialog.h>
#include <wx/propgrid/propgrid.h>
#include <wx/propgrid/advprops.h>

#include <filesystem>
#include <map>

class wxListCtrlVirtual : public wxListCtrl {
private:
	std::function<wxString(long item)> m_get_item_text_cb;
	std::function<wxListItemAttr*(long item)> m_get_item_attr_cb;
	std::function<int(long item)> m_get_item_image_cb;
	wxString OnGetItemText(long item,long column) const { if(m_get_item_text_cb) return(m_get_item_text_cb(item)); return("");};
	wxListItemAttr* OnGetItemAttr(long item) const { if(m_get_item_attr_cb) return(m_get_item_attr_cb(item)); return(NULL); };
	int OnGetItemImage(long item) const { if(m_get_item_image_cb) return(m_get_item_image_cb(item)); return(-1);};
public:
	wxListCtrlVirtual(wxWindow* parent,wxWindowID id,const wxPoint& pos=wxDefaultPosition,const wxSize& size=wxDefaultSize,long style=wxLC_ICON,const wxValidator& validator=wxDefaultValidator,const wxString& name=wxListCtrlNameStr)
		: wxListCtrl(parent,id,pos,size,style,validator,name) {};
	//virtual ~wxListCtrlSprite() = default;

	// set callback function for wxListCtrl->GetItemText() callback
	void SetGetItemTextCb(std::function<wxString(long item)> cb) { m_get_item_text_cb = cb;};
	// set callback function for wxListCtrl->GetItemAttr() callback
	void SetGetItemAttrCb(std::function<wxListItemAttr* (long item)> cb) { m_get_item_attr_cb = cb; };
	// set callback function for wxListCtrl->GetItemImage() callback
	void SetGetItemImageCb(std::function<int(long item)> cb) { m_get_item_image_cb = cb; };
};


// use to store wxTreeCtrl item states, and restore them after new fillup
class wxTreeLister{
public:

	wxTreeLister() {};
	wxTreeLister(wxTreeCtrl* ctrl,wxTreeItemId id=wxTreeItemId(),std::string root_str="",int level=0) { treeCtrlRecStates(ctrl,id,root_str,level); };
	~wxTreeLister() {};

	class TreeCtrlState {
	public:
		int level;
		bool state;
		bool sel;
		std::string name;
	};
	std::vector<TreeCtrlState> list;	

	// build recoursive list of tree elements with names, level and expand states
	void treeCtrlRecStates(wxTreeCtrl* ctrl,wxTreeItemId id=wxTreeItemId(),std::string root_str="",int level=0)
	{
		if(!id.IsOk() && level==0)
			id = ctrl->GetRootItem();
		if(!id.IsOk())
			return;
		wxTreeItemIdValue cookie;
		auto node_id = ctrl->GetFirstChild(id,cookie);
		while(node_id.IsOk())
		{
			auto new_root_str = root_str + "->" + ctrl->GetItemText(node_id).ToStdString();
			TreeCtrlState state ={level, ctrl->IsExpanded(node_id), ctrl->IsSelected(node_id), new_root_str};
			list.push_back(state);
			treeCtrlRecStates(ctrl,node_id,new_root_str,level+1);
			node_id = ctrl->GetNextChild(id,cookie);
		}
	}

	// try set expand state based on recoursive list of previous states
	void treeCtrlSetStates(wxTreeCtrl* ctrl,wxTreeItemId id=wxTreeItemId(),std::string root_str="",int level=0)
	{
		if(!id.IsOk() && level==0)
			id = ctrl->GetRootItem();
		if(!id.IsOk())
			return;
		wxTreeItemIdValue cookie;
		auto node_id = ctrl->GetFirstChild(id,cookie);
		while(node_id.IsOk())
		{
			auto new_root_str = root_str + "->" + ctrl->GetItemText(node_id).ToStdString();
			for(auto& item: list)
				if(item.level == level && item.name.compare(new_root_str) == 0)
				{
					if(item.state)
						ctrl->Expand(node_id);
					if(item.sel)
						ctrl->SelectItem(node_id);
					break;
				}
			treeCtrlSetStates(ctrl,node_id,new_root_str,level+1);
			node_id = ctrl->GetNextChild(id,cookie);
		}
		if(level)
			return;
		auto sel_id = ctrl->GetSelection();
		if(sel_id.IsOk() && !ctrl->IsVisible(sel_id))
			ctrl->EnsureVisible(sel_id);
	}
};

// PropGrid client object holding data type and pointer to linked variable
class wxPGobj : public wxClientData
{
private:
	
	// update value applying mask if provided (for bit flags or enums within integer)
	void UpdateWithMask(int value)
	{
		if(m_mask)
		{
			int shift = std::countr_zero(static_cast<unsigned int>(m_mask));
			value = ((value<<shift) & m_mask) | (*(int*)m_data & ~m_mask);
		}
		*(int*)m_data = value;
	}

	// copy value to destination applying mask if provided (for bit flags or enums within integer)
	void CopyWithMask(int* dest)
	{
		int value = *(int*)m_data;
		if(m_mask)
			value = (value & m_mask) | (*(int*)dest & ~m_mask);
		*(int*)dest = value;
	}

public:
	enum class DataType
	{
		UINT,
		INT,
		BOOL,
		REAL,
		STRING,
		WSTRING,
		ENUM,
		ENUM_STR,
		ARRAY,
		BITARRAY
	};

	DataType m_type;
	void* m_data;
	int m_mask;
	wxPGProperty *m_prop;

	wxPGobj(wxPGProperty *prop,DataType type,void* data, int mask=0) :
		m_type(type),
		m_data(data),
		m_mask(mask),
		m_prop(prop)
	{};

	bool Update()
	{
		if(m_type == wxPGobj::DataType::INT)
			*(int*)m_data = m_prop->GetValue().GetLong();
		else if(m_type == wxPGobj::DataType::UINT)
			*(unsigned int*)m_data = m_prop->GetValue().GetLong();
		else if(m_type == wxPGobj::DataType::BOOL)
			UpdateWithMask(m_prop->GetValue().GetBool());
		else if(m_type == wxPGobj::DataType::REAL)
			*(double*)m_data = m_prop->GetValue().GetReal();
		else if(m_type == wxPGobj::DataType::STRING)
			*(std::string*)m_data = m_prop->GetValue().GetString();
		else if(m_type == wxPGobj::DataType::WSTRING)
			*(std::wstring*)m_data = m_prop->GetValue().GetString();
		else if(m_type == wxPGobj::DataType::ENUM)
			UpdateWithMask(m_prop->GetValue().GetLong());
		else if(m_type == wxPGobj::DataType::ENUM_STR)
		{
			int value = m_prop->GetValue().GetLong();
			auto list = m_prop->GetChoices();
			for(int k = 0; k < list.GetCount(); k++)
				if(list.GetValue(k) == value)
					*(std::string*)m_data = (value < 0)?std::string(""):list.GetLabel(k).ToStdString();
		}
		else if(m_type == wxPGobj::DataType::ARRAY)
		{
			auto data = (std::vector<int>*)m_data;
			data->clear();
			auto selections = m_prop->GetValue().GetArrayString();
			auto ch = m_prop->GetChoices().GetLabels();
			for(auto &sel: selections)
			{
				auto sel_id = std::find(ch.begin(), ch.end(), sel);
				if(sel_id == ch.end())
					continue;
				data->push_back(sel_id - ch.begin());
			}				
		}
		else if(m_type == wxPGobj::DataType::BITARRAY)
		{
			auto data = (uint32_t*)m_data;
			*data = 0;
			auto selections = m_prop->GetValue().GetArrayString();
			auto ch = m_prop->GetChoices().GetLabels();
			for(auto &sel: selections)
			{
				auto sel_id = std::find(ch.begin(), ch.end(), sel);
				if(sel_id == ch.end())
					continue;
				*data |= 1 << (sel_id - ch.begin() + m_mask);
			}				
		}
		else
			return(false);
		return(true);
	};

	// copy property value from source to destination assuming both source and dest are part of same structure type
	bool Copy(void *src_ref, void *dest_ref)
	{
		void *dest = (void*)((char*)m_data - (char*)src_ref + (char*)dest_ref);

		if(m_type == wxPGobj::DataType::INT)
			*(int*)dest = *(int*)m_data;
		else if(m_type == wxPGobj::DataType::UINT)
			*(unsigned int*)dest = *(unsigned int*)m_data;
		else if(m_type == wxPGobj::DataType::BOOL)
			CopyWithMask((int*)dest);
		else if(m_type == wxPGobj::DataType::REAL)
			*(double*)dest = *(double*)m_data;
		else if(m_type == wxPGobj::DataType::STRING)
			*(std::string*)dest = *(std::string*)m_data;
		else if(m_type == wxPGobj::DataType::WSTRING)
			*(std::wstring*)dest = *(std::wstring*)m_data;
		else if(m_type == wxPGobj::DataType::ENUM)
			CopyWithMask((int*)dest);
		else if(m_type == wxPGobj::DataType::ENUM_STR)
			*(std::string*)dest = *(std::string*)m_data;
		else if(m_type == wxPGobj::DataType::ARRAY)
			*(std::vector<int>*)dest = *(std::vector<int>*)m_data;
		else if(m_type == wxPGobj::DataType::BITARRAY)
			*(uint32_t*)dest = *(uint32_t*)m_data;
		else
			return(false);
		return(true);
	};

};

// PropGrid integer property using pointer to linked variable
class wxIntPropertyExt : public wxIntProperty
{
public:
	wxIntPropertyExt(const wxString& label,const wxString& name,int* value,int min_range=-INT_MIN,int max_range=INT_MAX)
		: wxIntProperty(label,name,*value)
	{
		SetAttribute(wxPG_ATTR_MIN,min_range);
		SetAttribute(wxPG_ATTR_MAX,max_range);
		SetClientObject(new wxPGobj(this,wxPGobj::DataType::INT,value));
	}
};

// PropGrid real property using pointer to linked variable
class wxRealPropertyExt : public wxFloatProperty
{
public:
	wxRealPropertyExt(const wxString& label,const wxString& name,double* value,int display_prec=1,double min_range=NAN,double max_range=NAN)
		: wxFloatProperty(label,name,*value)
	{
		if(!isnan(min_range))
			SetAttribute(wxPG_ATTR_MIN,min_range);
		if(!isnan(max_range))
			SetAttribute(wxPG_ATTR_MAX,max_range);
		SetAttribute(wxPG_FLOAT_PRECISION,display_prec);
		SetClientObject(new wxPGobj(this,wxPGobj::DataType::REAL,value));
	}
};

// PropGrid boolean property using pointer to linked variable
class wxBoolPropertyExt : public wxBoolProperty
{
private:
	bool MaskValue(int value,int mask)
	{
		if(!mask)
			return(value);
		int shift = std::countr_zero(static_cast<unsigned int>(mask));
		mask >>= shift;
		value = (value>>shift) & mask;
		return(!!value);
	}

public:
	wxBoolPropertyExt(const wxString& label,const wxString& name,int* value,int mask=0)
		: wxBoolProperty(label,name,MaskValue(*value,mask))
	{
		SetClientObject(new wxPGobj(this,wxPGobj::DataType::BOOL,value,mask));
	}
	wxBoolPropertyExt(const wxString& label, const wxString& name, bool* value)
		: wxBoolProperty(label, name, *value)
	{
		SetClientObject(new wxPGobj(this,wxPGobj::DataType::BOOL, value));
	}
};

// PropGrid unsigned integer property using pointer to linked variable
class wxUIntPropertyExt : public wxUIntProperty
{
public:
	wxUIntPropertyExt(const wxString& label,const wxString& name,unsigned int* value)
		: wxUIntProperty(label,name,*value)
	{
		SetClientObject(new wxPGobj(this,wxPGobj::DataType::UINT,value));
	}
};

// PropGrid string property using pointer to linked variable
class wxStringPropertyExt : public wxStringProperty
{
public:
	wxStringPropertyExt(const wxString& label,const wxString& name,std::string *value,int max_len=-1)
		: wxStringProperty(label,name,*value)
	{
		if(max_len)
			SetMaxLength(max_len);
		SetClientObject(new wxPGobj(this,wxPGobj::DataType::STRING,value));
	};

	wxStringPropertyExt(const wxString& label,const wxString& name,std::wstring* value,int max_len=-1)
		: wxStringProperty(label,name,*value)
	{
		if(max_len)
			SetMaxLength(max_len);
		SetClientObject(new wxPGobj(this,wxPGobj::DataType::WSTRING,value));
	};
};

// PropGrid unsigned integer property using pointer to linked variable
class wxEnumPropertyExt : public wxEnumProperty
{
private:
	
	int MaskValue(int value,int mask)
	{
		if(!mask)
			return(value);
		int shift = std::countr_zero(static_cast<unsigned int>(mask));
		mask >>= shift;
		value = (value>>shift) & mask;
		return(value);
	}

	int GetIndex(std::string value, wxPGChoices& choices)
	{		
		for(int k = 0; k < choices.GetCount(); k++)
			if(choices.GetLabel(k) == value)
				return(choices.GetValue(k));
		return(-1);
	}

public:
	
	// enum with index value
	wxEnumPropertyExt(const wxString& label,const wxString& name,wxPGChoices &choices, int *value, int mask=0)
		: wxEnumProperty(label,name,choices,MaskValue(*value,mask))
	{
		SetClientObject(new wxPGobj(this,wxPGobj::DataType::ENUM,value,mask));
	}
	
	// enum with string value, index -1 is assumes as no selection and will set value of ""
	wxEnumPropertyExt(const wxString& label,const wxString& name,wxPGChoices& choices,std::string* value)
		: wxEnumProperty(label,name,choices,GetIndex(*value,choices))
	{
		SetClientObject(new wxPGobj(this,wxPGobj::DataType::ENUM_STR,value));
	}
};

// PropGrid multi-choice strings with selection indices vector using linked variable
class wxMultiChoicePropertyExt : public wxMultiChoiceProperty
{
private:
	wxArrayString GenSelections(wxPGChoices& choices, std::vector<int> *values)
	{		
		auto ch_list = choices.GetLabels();
		wxArrayString list;
		for(auto id: *values)
			list.push_back(ch_list[id]);
		return(list);
	};
	wxArrayString GenSelections(wxPGChoices& choices, uint32_t *values,int shift = 0)
	{		
		auto ch_list = choices.GetLabels();
		wxArrayString list;
		for(int k = 0; k < choices.GetCount(); k++)
			if(*values & (1 << (k + shift)))
				list.push_back(ch_list[k]);
		return(list);
	};
public:
	wxMultiChoicePropertyExt(const wxString& label,const wxString& name,wxPGChoices& choices,std::vector<int> *value)
		: wxMultiChoiceProperty(label,name,choices,GenSelections(choices,value))
	{
		SetClientObject(new wxPGobj(this,wxPGobj::DataType::ARRAY,value));
	};
	wxMultiChoicePropertyExt(const wxString& label,const wxString& name,wxPGChoices& choices,uint32_t *value,int shift = 0)
		: wxMultiChoiceProperty(label,name,choices,GenSelections(choices,value,shift))
	{
		SetClientObject(new wxPGobj(this,wxPGobj::DataType::BITARRAY,value,shift));
	};
};





std::filesystem::path GetExecutableDir();
wxBitmapBundle LoadSVGiconsBundle(const char* resource_name);
int AssignSVGresourceToMenu(wxMenu* frame,int item_id,const char* resource_name);
int AssignSVGresourceToMenu(wxMenuItem* item,const char* resource_name);

int RescaleWindowDPI(wxWindow *win);
wxPGChoices& MapToPGenumChoices(const std::map<int,std::string>& map);
wxPGChoices& MapToPGenumChoices(const std::map<int,std::wstring>& map);
int getPGcount(wxPropertyGrid* pg);
int setPGsize(wxPropertyGrid* pg,int max_count=10,int min_count=1);
int GetPGselectionID(wxPropertyGrid* pg);
void SetPQselectionByID(wxPropertyGrid* pg,int targetIndex);
wxPGProperty* GetPGselectionID(wxPropertyGrid* pg,const std::string &name);