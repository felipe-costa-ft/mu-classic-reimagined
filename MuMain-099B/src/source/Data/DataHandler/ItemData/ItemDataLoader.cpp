#include "stdafx.h"

#include "ItemDataLoader.h"
#include "Protocol099B/ItemInfo099B.h"
#include <type_traits>
#include "Data/DataHandler/DataFileIO.h"
#include "Data/GameData/ItemData/ItemStructs.h"
#include "Core/Globals/_struct.h"
#include "Core/Globals/_define.h"
#include "Engine/Object/ZzzInfomation.h"
#include "Data/Translation/MultiLanguage.h"
#include "GameLogic/Events/CSChaosCastle.h"
#include <sstream>

#ifdef _EDITOR
#include "UI/Console/MuEditorConsoleUI.h"
#include "Core/Utilities/StringUtils.h"
#endif

// External references
extern ITEM_ATTRIBUTE* ItemAttribute;

namespace
{
    // Original 0.99B client layout. Only the first five classes existed.
    struct ClassicItem
    {
        char Name[30];
        BYTE TwoHand, Level, m_byItemSlot, m_wSkillIndex, Width, Height;
        BYTE DamageMin, DamageMax, SuccessfulBlocking, Defense, MagicDefense;
        BYTE WeaponSpeed, WalkSpeed, Durability, MagicDur, MagicPower;
        WORD RequireStrength, RequireDexterity, RequireEnergy, RequireCharisma;
        BYTE RequireLevel, Value;
        int iZen;
        BYTE AttType, RequireClass[5], Resistance[8];
        static constexpr WORD RequireVitality = 0;
    };
    static_assert(sizeof(ClassicItem) == 76 && offsetof(ClassicItem, iZen) == 56);
    constexpr int ClassicCount = Mu099B::ItemSectionCount * Mu099B::ItemsPerGroup;
    static_assert(MAX_ITEM == Mu099B::ItemSectionCount * Mu099B::ClientItemsPerGroup);
}

bool ItemDataLoader::Load(wchar_t* fileName)
{
    FILE* fp = _wfopen(fileName, L"rb");
    if (!fp && errno == ENOENT &&
        _wcsicmp(fileName, L"Data\\Local\\Eng\\Item_Eng.bmd") == 0 &&
        GetFileAttributesW(L"Data/Classic099/Item_Eng.bmd") != INVALID_FILE_ATTRIBUTES)
    {
        fp = _wfopen(L"Data/Classic099/Item_Eng.bmd", L"rb");
    }
    if (fp == NULL)
    {
        std::wstringstream ss;
        ss << fileName << L" - File not exist.";
        DataFileIO::ShowErrorAndExit(ss.str().c_str());
        return false;
    }

    // Get file size to determine structure version
    fseek(fp, 0, SEEK_END);
    long fileSize = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    const int LegacySize = sizeof(ITEM_ATTRIBUTE_FILE_LEGACY);
    const int NewSize = sizeof(ITEM_ATTRIBUTE_FILE);
    const long expectedLegacySize = LegacySize * MAX_ITEM + sizeof(DWORD);
    const long expectedNewSize = NewSize * MAX_ITEM + sizeof(DWORD);

    bool isLegacyFormat = (fileSize == expectedLegacySize);
    bool success = false;

#ifdef _EDITOR
    if (isLegacyFormat)
    {
        g_MuEditorConsoleUI.LogEditor("Detected legacy item format (30-byte names)");
    }
#endif

    if (fileSize == sizeof(ClassicItem) * ClassicCount + sizeof(DWORD))
    {
        success = LoadFormat<ClassicItem>(fp, L"0.99B");
        if (success) g_ErrorReport.Write(L"Loaded classic item table (512 slots).\r\n");
    }
    else if (isLegacyFormat)
    {
        success = LoadLegacyFormat(fp, fileSize);
    }
    else
    {
        success = LoadNewFormat(fp, fileSize);
    }

    fclose(fp);

#ifdef _EDITOR
    if (success)
    {
        // Count non-empty items (items with names)
        int itemCount = 0;
        for (int i = 0; i < MAX_ITEM; i++)
        {
            if (ItemAttribute[i].Name[0] != L'\0')
            {
                itemCount++;
            }
        }

        wchar_t successMsg[256];
        mu_swprintf(successMsg, L"Loaded %d items from %ls", itemCount, fileName);
        g_MuEditorConsoleUI.LogEditor(StringUtils::WideToNarrow(successMsg));
    }
#endif

    return success;
}

template<typename TFileFormat>
bool ItemDataLoader::LoadFormat(FILE* fp, const wchar_t* formatName)
{
    const int Size = sizeof(TFileFormat);

    // Configure I/O
    DataFileIO::IOConfig config;
    config.itemSize = Size;
    constexpr bool classic = std::is_same_v<TFileFormat, ClassicItem>;
    config.itemCount = classic ? ClassicCount : MAX_ITEM;
    config.checksumKey = 0xE2F1;
    config.decryptRecord = [](BYTE* data, int size) { BuxConvert(data, size); };

    // Read buffer and checksum
    DWORD dwCheckSum;
    auto buffer = DataFileIO::ReadBuffer(fp, config, &dwCheckSum);
    if (!buffer)
    {
        std::wstringstream ss;
        ss << L"Failed to read item file (" << formatName << L").";
        DataFileIO::ShowErrorAndExit(ss.str().c_str());
        return false;
    }

    // Verify checksum
    if (!DataFileIO::VerifyChecksum(buffer.get(), config, dwCheckSum))
    {
        std::wstringstream ss;
        ss << L"Item file corrupted (" << formatName << L").";
        DataFileIO::ShowErrorAndExit(ss.str().c_str());
        return false;
    }

    // Decrypt buffer
    DataFileIO::DecryptBuffer(buffer.get(), config);

    // Copy items
    BYTE* pSeek = buffer.get();
    if constexpr (classic)
        std::fill_n(ItemAttribute, MAX_ITEM, ITEM_ATTRIBUTE{});
    for (int i = 0; i < config.itemCount; i++)
    {
        TFileFormat source;
        memcpy(&source, pSeek, sizeof(source));
        if constexpr (classic) source.Name[sizeof(source.Name) - 1] = 0;
        const auto index = classic ? Mu099B::ToClientItemIndex(static_cast<uint16_t>(i)) : i;
        CopyItemAttributeFromSource(ItemAttribute[index], source);
        pSeek += Size;
    }

    return true;
}

bool ItemDataLoader::LoadLegacyFormat(FILE* fp, long fileSize)
{
    return LoadFormat<ITEM_ATTRIBUTE_FILE_LEGACY>(fp, L"legacy format");
}

bool ItemDataLoader::LoadNewFormat(FILE* fp, long fileSize)
{
    return LoadFormat<ITEM_ATTRIBUTE_FILE>(fp, L"new format");
}