#include "RocrowRanking.h"
#include "GameSettings.h"
#include "Trace.h"
#include "../Platform/Platform.h"

#include "tinyxml.h"

#include <algorithm>
#include <cstdio>
#include <ctime>

//======================================================================================================================
std::string RocrowRanking::GetPath() const
{
    // (FalconryRC keeps the file name from when there was only the one ranking, so its best times carry on)
    return Platform::GetUserSettingsPath() + (mMode == MODE_LURE_PLANE ? "RocrowLurePlaneRanking.xml" : "RocrowRanking.xml");
}

//======================================================================================================================
void RocrowRanking::Load()
{
    mEntries.clear();
    mLastName.clear();

    TiXmlDocument doc;
    if (!doc.LoadFile(GetPath().c_str()))
        return;
    const TiXmlElement* root = doc.FirstChildElement("RocrowRanking");
    if (!root)
        return;
    if (const char* lastName = root->Attribute("lastName"))
        mLastName = lastName;

    for (const TiXmlElement* e = root->FirstChildElement("Entry") ; e && (int) mEntries.size() < MAX_ENTRIES ;
        e = e->NextSiblingElement("Entry"))
    {
        Entry entry;
        double time = 0.0;
        if (e->QueryDoubleAttribute("time", &time) != TIXML_SUCCESS || time <= 0.0)
            continue;
        entry.mTime = (float) time;
        if (const char* s = e->Attribute("name"))
            entry.mName = s;
        if (const char* s = e->Attribute("aeroplane"))
            entry.mAeroplane = s;
        int points = -1;
        if (e->QueryIntAttribute("points", &points) == TIXML_SUCCESS)
            entry.mPoints = points;
        int falcon = -1;
        if (e->QueryIntAttribute("falcon", &falcon) == TIXML_SUCCESS)
            entry.mFalcon = falcon;
        if (const char* s = e->Attribute("date"))
            entry.mDate = s;
        mEntries.push_back(entry);
    }
    // Keep it in order whatever the file says
    std::stable_sort(mEntries.begin(), mEntries.end(), [](const Entry& a, const Entry& b) {return a.mTime < b.mTime;});
}

//======================================================================================================================
bool RocrowRanking::Save() const
{
    TiXmlDocument doc;
    doc.LinkEndChild(new TiXmlDeclaration("1.0", "UTF-8", ""));
    TiXmlElement* root = new TiXmlElement("RocrowRanking");
    root->SetAttribute("lastName", mLastName.c_str());
    doc.LinkEndChild(root);
    for (const Entry& entry : mEntries)
    {
        TiXmlElement* e = new TiXmlElement("Entry");
        e->SetAttribute("name", entry.mName.c_str());
        e->SetDoubleAttribute("time", entry.mTime);
        e->SetAttribute("aeroplane", entry.mAeroplane.c_str());
        if (entry.mPoints >= 0)
            e->SetAttribute("points", entry.mPoints);
        if (entry.mFalcon >= 0)
            e->SetAttribute("falcon", entry.mFalcon);
        e->SetAttribute("date", entry.mDate.c_str());
        root->LinkEndChild(e);
    }
    const bool saved = doc.SaveFile(GetPath().c_str());
    if (!saved)
    {
        TRACE_FILE_IF(ONCE_1) TRACE("Failed to save the ROCROW ranking to %s", GetPath().c_str());
    }
    return saved;
}

//======================================================================================================================
int RocrowRanking::GetQualifyingPosition(float time) const
{
    if (time <= 0.0f)
        return -1;
    int position = 0;
    while (position < (int) mEntries.size() && mEntries[position].mTime <= time)
        ++position;
    return position < MAX_ENTRIES ? position : -1;
}

//======================================================================================================================
int RocrowRanking::Add(const Entry& entry)
{
    const int position = GetQualifyingPosition(entry.mTime);
    if (position < 0)
        return -1;
    mEntries.insert(mEntries.begin() + position, entry);
    if ((int) mEntries.size() > MAX_ENTRIES)
        mEntries.resize(MAX_ENTRIES);
    return position;
}

//======================================================================================================================
std::string RocrowRanking::Format(int highlight, Language language) const
{
    std::string text = std::string(TXT(PS_ROCROWRANKING)) + "\n\n";
    if (mEntries.empty())
        return text + TXT(PS_ROCROWNORANKING);

    for (size_t i = 0 ; i != mEntries.size() ; ++i)
    {
        const Entry& entry = mEntries[i];
        std::string hunt = entry.mPoints >= 0 ? std::to_string(entry.mPoints) + " " + TXT(PS_ROCROWPOINTS) : "-";
        if (entry.mFalcon == Options::FALCON_PEREGRINE)
            hunt += std::string(", ") + TXT(PS_PEREGRINE);
        else if (entry.mFalcon == Options::FALCON_GYRFALCON)
            hunt += std::string(", ") + TXT(PS_GYRFALCON);
        char line[256];
        snprintf(line, sizeof(line), "%s%2d.  %s   %s   (%s, %s)\n", (int) i == highlight ? ">> " : "", (int) i + 1,
            FormatTime(entry.mTime).c_str(), entry.mName.c_str(), hunt.c_str(), entry.mDate.c_str());
        text += line;
    }
    return text;
}

//======================================================================================================================
std::string RocrowRanking::GetToday()
{
    const std::time_t now = std::time(nullptr);
    std::tm local = *std::localtime(&now);
    char date[16];
    std::strftime(date, sizeof(date), "%Y-%m-%d", &local);
    return date;
}

//======================================================================================================================
std::string RocrowRanking::CleanName(const std::string& name, const char* defaultName)
{
    std::string clean;
    for (char c : name)
    {
        // Control characters (newlines etc.) would only spoil the table
        if ((unsigned char) c >= 32)
            clean += c;
    }
    const size_t first = clean.find_first_not_of(' ');
    if (first == std::string::npos)
        return defaultName;
    clean = clean.substr(first, clean.find_last_not_of(' ') - first + 1);

    // Limit the length without cutting a multi-byte UTF-8 character (e.g. an accented letter) in half
    if (clean.size() > MAX_NAME_LENGTH)
    {
        size_t cut = MAX_NAME_LENGTH;
        while (cut > 0 && ((unsigned char) clean[cut] & 0xC0) == 0x80)
            --cut;
        clean.resize(cut);
    }
    return clean;
}

//======================================================================================================================
std::string RocrowRanking::FormatTime(float seconds)
{
    char txt[32];
    const int minutes = (int) (seconds / 60.0f);
    if (minutes > 0)
        snprintf(txt, sizeof(txt), "%d:%04.1f", minutes, seconds - minutes * 60.0f);
    else
        snprintf(txt, sizeof(txt), "%.1f s", seconds);
    return txt;
}
