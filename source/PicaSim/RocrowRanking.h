#ifndef ROCROW_RANKING_H
#define ROCROW_RANKING_H

#include "PicaStrings.h"

#include <string>
#include <vector>

//======================================================================================================================
/// The ROCROW challenge's local best times: the fastest winning missions, with the pilot's name, the points, the
/// falcon that hunted it and the date - one ranking for each falconry mode, kept in the user settings folder
/// (FalconryRC in RocrowRanking.xml, the lure plane in RocrowLurePlaneRanking.xml). Also remembers the last name
/// entered, to offer it again next time.
class RocrowRanking
{
public:
    /// Which falconry mode the ranking is for
    enum Mode {MODE_FALCONRY_RC, MODE_LURE_PLANE};
    explicit RocrowRanking(Mode mode = MODE_FALCONRY_RC) : mMode(mode) {}

    struct Entry
    {
        std::string mName;
        float mTime = 0.0f;         ///< Mission time in seconds - lower is better
        std::string mAeroplane;
        int mPoints = -1;           ///< The mission's points, or -1 if not known (entries saved before there were any)
        int mFalcon = -1;           ///< Options::FalconSpecies, or -1 if not known (entries saved before it was chosen)
        std::string mDate;          ///< YYYY-MM-DD
    };

    static const int MAX_ENTRIES = 10;
    static const size_t MAX_NAME_LENGTH = 20;

    /// Reads the ranking from the user settings folder (an empty ranking if there isn't one yet)
    void Load();
    /// Writes it back. Returns false if it couldn't be saved.
    bool Save() const;

    /// Where a winning time would go in the ranking (0 = first), or -1 if it isn't fast enough to get in
    int GetQualifyingPosition(float time) const;
    /// Inserts a winning time (if it qualifies) and returns its position, or -1
    int Add(const Entry& entry);

    const std::vector<Entry>& GetEntries() const {return mEntries;}
    const std::string& GetLastName() const {return mLastName;}
    void SetLastName(const std::string& name) {mLastName = name;}

    /// The ranking as text, one line per entry, marking the entry at highlight (if >= 0)
    std::string Format(int highlight, Language language) const;

    /// Today's date as YYYY-MM-DD
    static std::string GetToday();
    /// Tidies up a name typed in by the player: trims spaces and limits its length, falling back to defaultName if
    /// nothing is left
    static std::string CleanName(const std::string& name, const char* defaultName);
    /// e.g. "2:05.3", or "45.3 s" under a minute
    static std::string FormatTime(float seconds);

private:
    std::string GetPath() const;

    Mode mMode;
    std::vector<Entry> mEntries;
    std::string mLastName;
};

#endif
