// BuffScriptLoader.cpp: implementation of the CBuffScriptLoader class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "../../../ThirdParty/json.hpp"
#include <fstream>
#include "Core/Utilities/ReadScript.h"
#include "UI/Legacy/UIManager.h"
#include "GameLogic/Items/ItemAddOptioninfo.h"
#include "w_BuffScriptLoader.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

namespace
{
    void CutTokenString(wchar_t* pcCuttoken, std::list<std::wstring>& out)
    {
        if (wcslen(pcCuttoken) == 0) return;

        int cutpos = 0;

        for (int i = 0; i < MAX_DESCRIPT_LENGTH; ++i)
        {
            if (pcCuttoken[i] == '/' || pcCuttoken[i] == 0)
            {
                wchar_t Temp[MAX_DESCRIPT_LENGTH] = { 0, };
                wcsncpy(Temp, pcCuttoken + cutpos, i - cutpos);
                out.push_back(Temp);
                cutpos = i + 1;

                if (pcCuttoken[i] == 0) return;
            }
        }
    }
}

BuffInfo::BuffInfo() : s_ItemType(255), s_ItemIndex(255), s_BuffIndex(0),
s_BuffEffectType(0), s_BuffClassType(0), s_NoticeType(0), s_ClearType(0)
{
    memset(&s_BuffName, 0, sizeof(s_BuffName));
    memset(&s_BuffDescript, 0, sizeof(s_BuffDescript));
}

BuffInfo::~BuffInfo()
{
}

BuffScriptLoaderPtr BuffScriptLoader::Make()
{
    BuffScriptLoaderPtr info(new BuffScriptLoader());
    return info;
}

BuffScriptLoader::BuffScriptLoader()
{
    std::wstring filename = L"data/local/" + g_strSelectedML + L"/BuffEffect_" + g_strSelectedML + L".bmd";

    if (!Load(filename))
    {
        assert(0);
    }
}

BuffScriptLoader::~BuffScriptLoader()
{
}

bool BuffScriptLoader::LoadJson()
{
    std::ifstream input("Data/Buffs/Buffs.json");
    if (!input) return false;
    const char* language = g_strSelectedML == L"Por" ? "pt" : g_strSelectedML == L"Spn" ? "es" : "en";
    BuffInfoMap entries;
    try
    {
        const auto data = nlohmann::json::parse(input);
        if (data.at("formatVersion") != 1 || !data.at("buffs").is_array()) return false;
        for (const auto& row : data.at("buffs"))
        {
            const int id = row.at("number").get<int>();
            const int group = row.at("group").get<int>();
            if (id <= 0 || id >= eBuff_Count || group < 0 || group > 255) return false;
            BuffInfo info;
            info.s_BuffIndex = static_cast<short>(id);
            info.s_BuffEffectType = static_cast<BYTE>(group);
            const auto kind = row.at("kind").get<std::string>();
            if (kind != "buff" && kind != "debuff") return false;
            info.s_BuffClassType = kind == "buff" ? eBuffClass_Buff : eBuffClass_DeBuff;
            if (row.contains("item"))
            {
                int type = row.at("item").at("group").get<int>();
                int number = row.at("item").at("number").get<int>();
                if (type < 0 || type >= 16 || number < 0 || number > 255) return false;
                info.s_ItemType = static_cast<BYTE>(type);
                info.s_ItemIndex = static_cast<BYTE>(number);
            }
            const auto& names = row.at("displayName");
            auto name = names.value(language, names.value("en", std::string{}));
            CMultiLanguage::ConvertFromUtf8(info.s_BuffName, name.c_str(), MAX_BUFF_NAME_LENGTH);
            if (row.contains("description"))
            {
                const auto& texts = row.at("description");
                auto text = texts.value(language, texts.value("en", std::string{}));
                CMultiLanguage::ConvertFromUtf8(info.s_BuffDescript, text.c_str(), MAX_DESCRIPT_LENGTH);
                CutTokenString(info.s_BuffDescript, info.s_BuffDescriptlist);
            }
            if (!entries.emplace(static_cast<eBuffState>(id), info).second) return false;
        }
    }
    catch (const nlohmann::json::exception&)
    {
        return false;
    }
    if (entries.empty()) return false;
    m_Info.swap(entries);
    g_ErrorReport.Write(L"Loaded %d effects from Data/Buffs/Buffs.json.\r\n", static_cast<int>(m_Info.size()));
    return true;
}

bool BuffScriptLoader::Load(const std::wstring& pchFileName)
{
    FILE* fp = _wfopen(pchFileName.c_str(), L"rb");

    if (!fp && errno == ENOENT && LoadJson()) return true;
    if (fp != NULL)
    {
        DWORD structsize = sizeof(_BUFFINFO);

        DWORD listsize;
        fread(&listsize, sizeof(DWORD), 1, fp);

        BYTE* Buffer = new BYTE[structsize * listsize];
        fread(Buffer, structsize * listsize, 1, fp);

        DWORD dwCheckSum;
        fread(&dwCheckSum, sizeof(DWORD), 1, fp);

        fclose(fp);
        if (dwCheckSum != GenerateCheckSum2(Buffer, structsize * listsize, 0xE2F1))
        {
            wchar_t Text[256];
            mu_swprintf(Text, L"%ls - File corrupted.", pchFileName.c_str());
            g_ErrorReport.Write(Text);
            MessageBox(g_hWnd, Text, NULL, MB_OK);
            SendMessage(g_hWnd, WM_DESTROY, 0, 0);
        }
        else
        {
            BYTE* pSeek = Buffer;

            for (DWORD i = 0; i < listsize; i++)
            {
                _BUFFINFO tempbuffinfo;

                BuxConvert(pSeek, structsize);
                memcpy(&tempbuffinfo, pSeek, structsize);

                BuffInfo buffinfo;
                buffinfo.s_BuffIndex = tempbuffinfo.s_BuffIndex;
                buffinfo.s_BuffEffectType = tempbuffinfo.s_BuffEffectType;
                buffinfo.s_ItemType = tempbuffinfo.s_ItemType;
                buffinfo.s_ItemIndex = tempbuffinfo.s_ItemIndex;

                CMultiLanguage::ConvertFromUtf8(buffinfo.s_BuffName, tempbuffinfo.s_BuffName, MAX_BUFF_NAME_LENGTH);
                CMultiLanguage::ConvertFromUtf8(buffinfo.s_BuffDescript, tempbuffinfo.s_BuffDescript, MAX_DESCRIPT_LENGTH);

                buffinfo.s_BuffClassType = tempbuffinfo.s_BuffClassType;
                buffinfo.s_NoticeType = tempbuffinfo.s_NoticeType;
                buffinfo.s_ClearType = tempbuffinfo.s_ClearType;

                CutTokenString(buffinfo.s_BuffDescript, buffinfo.s_BuffDescriptlist);
                m_Info.insert(std::make_pair(static_cast<eBuffState>(buffinfo.s_BuffIndex), buffinfo));

                pSeek += structsize;
            }
        }
        delete[] Buffer;
    }
    else
    {
        wchar_t Text[256];
        mu_swprintf(Text, L"%ls - File not exist.", pchFileName.c_str());
        g_ErrorReport.Write(Text);
        MessageBox(g_hWnd, Text, NULL, MB_OK);
        SendMessage(g_hWnd, WM_DESTROY, 0, 0);
    }

    return true;
}

const BuffInfo BuffScriptLoader::GetBuffinfo(eBuffState type) const
{
    if (type >= eBuff_Count) return BuffInfo();

    auto iter = m_Info.find(type);

    if (iter != m_Info.end())
    {
        return (*iter).second;
    }

    return BuffInfo();
}

eBuffClass BuffScriptLoader::IsBuffClass(eBuffState type) const
{
    if (type >= eBuff_Count) return eBuffClass_Count;

    auto iter = m_Info.find(type);

    if (iter != m_Info.end())
    {
        return static_cast<eBuffClass>((*iter).second.s_BuffClassType);
    }
    else
    {
        return eBuffClass_Count;
    }
}

#ifdef KJH_PBG_ADD_INGAMESHOP_SYSTEM
int BuffScriptLoader::GetBuffIndex(int iItemCode)
{
    auto iter = m_Info.begin();

    int iterItemCode = 0;

    while (iter != m_Info.end())
    {
        iterItemCode = ITEMINDEX(iter->second.s_ItemType, iter->second.s_ItemIndex);

        if (iterItemCode == iItemCode)
            return iter->second.s_BuffIndex;

        iter++;
    }

    return -1;
}

int BuffScriptLoader::GetBuffType(int iItemCode)
{
    auto iter = m_Info.begin();

    int iterItemCode = 0;

    while (iter != m_Info.end())
    {
        iterItemCode = ITEMINDEX(iter->second.s_ItemType, iter->second.s_ItemIndex);

        if (iterItemCode == iItemCode)
            return iter->second.s_BuffEffectType;

        iter++;
    }

    return -1;
}
#endif // KJH_PBG_ADD_INGAMESHOP_SYSTEM