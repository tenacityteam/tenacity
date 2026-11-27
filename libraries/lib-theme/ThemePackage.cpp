/**********************************************************************

  Tenacity

  ThemePackage.cpp

  Avery King

  License: GPL v2 or later

**********************************************************************/

#include "ThemePackage.h"

#include <cassert>

#include <archive.h>
#include <archive_entry.h>
#include <simdjson.h>

#include "exceptions/ArchiveError.h"
#include "exceptions/IncompatibleTheme.h"
#include "exceptions/InvalidState.h"

using namespace ThemeExceptions;
using namespace simdjson;

#define THROW_NOT_IMPLEMENTED throw std::runtime_error("Not implemented")

ThemePackage::ThemePackage()
: mPackageArchive{nullptr},
  mColors{},
  mSubthemes{},
  mRecognizedColors{},
  mRecognizedBitmaps{},
  mIsMultiThemePackage{false}
{
}

ThemePackage& ThemePackage::operator=(ThemePackage&& other)
{
    mPackageArchive = other.mPackageArchive;
    other.mPackageArchive = nullptr;

    mColors = std::move(other.mColors);

    return *this;
}

ThemePackage::~ThemePackage()
{
    ClosePackage();
}

ThemePackage::ThemePackage(ThemePackage&& other)
{
    if (other.mPackageArchive)
    {
        mPackageArchive = other.mPackageArchive;
        other.mPackageArchive = nullptr;
    }

    mColors = std::move(other.mColors);
}

std::vector<char> ThemePackage::ReadFileFromArchive(const std::string& name)
{
    archive_entry* entry;

    // First, read the current header and stat it until we find the right entry
    while (archive_read_next_header(mPackageArchive, &entry) == ARCHIVE_OK)
    {
        std::string entryPath = archive_entry_pathname(entry);
        if (entryPath == name)
        {
            // Get the file's total number of bytes to properly allocate
            int64_t filesize = archive_entry_size(entry);
            std::vector<char> data(filesize);

            // Read the file's data
            la_ssize_t result = archive_read_data(mPackageArchive, data.data(), filesize);
            if (result < ARCHIVE_WARN)
            {
                return {};
            }

            return data;
        }
    }

    return {};
}

dom::element ThemePackage::GetParsedJsonData(const std::string& jsonFile)
{
    std::vector<char> data = ReadFileFromArchive(jsonFile);
    if (data.empty())
    {
        throw ArchiveError(ArchiveError::Type::OperationalError);
    }

    simdjson::padded_string paddedData(data.data(), data.size());
    return mParser.parse(paddedData);
}

void ThemePackage::OpenPackage(const std::string& path)
{
    // First, setup the archive object
    mPackageArchive = archive_read_new();
    if (!mPackageArchive)
    {
        throw ArchiveError(ArchiveError::Type::OperationalError);
    }

    // Only support .tar.gz files
    archive_read_support_format_tar(mPackageArchive);
    archive_read_support_filter_gzip(mPackageArchive);

    // Open the archive
    //
    // Note: the block size (4 KiB) was chosen arbitrarily. This may be
    // ignored, and that's fine.
    int error = archive_read_open_filename(mPackageArchive, path.c_str(), 4096);
    if (error != ARCHIVE_OK)
    {
        throw ArchiveError(ArchiveError::Type::OperationalError);
    }

    // TODO: Move all this to ThemePackage::LoadPackage()
    //
    // We can't parse any files here because libarchive does not support
    // randomly accessing file entries in archives. We'll move all this code
    // later.
    /*try
    {
        // Read info.json from the archive all into memory.
        dom::element info = GetParsedJsonData("info.json");

        // Check the minimum required app version
        dom::array versionArray = info["minAppVersion"];
        uint64_t requiredMajorVersion = versionArray.at(0);
        uint64_t requiredReleaseVersion = versionArray.at(1);

        // Note: we only check the first two components of the version number
        // because there shouldn't be any changes significant enough across
        // different revisions (e.g., 1.4.1 vs 1.4.2, etc).
        if (requiredMajorVersion > TENACITY_VERSION || requiredReleaseVersion > TENACITY_RELEASE)
        {
            // Will propogate outside this member function as we only catch
            // simdjson_error exceptions.
            throw IncompatibleTheme(
                requiredMajorVersion,
                requiredReleaseVersion,
                requiredReleaseVersion
            );
        }

        // Next, check if there are multiple subthemes
        auto subthemes = info["subthemes"];
        if (subthemes.error() != NO_SUCH_FIELD)
        {
            for (std::string_view subtheme : subthemes)
            {
                mSubthemes.push_back(subtheme);
            }

            mIsMultiThemePackage = true;
        } else
        {
            mIsMultiThemePackage = false;
        }

        // Get the theme's name (for single-theme packages only)
        if (!mIsMultiThemePackage)
        {
            mName = info["name"];
        }
    } catch (const simdjson_error& err)
    {
        // We should only reach here if we encounter an unexpected type. In
        // that case, the theme package is invalid.
        ClosePackage();
        throw ArchiveError(ArchiveError::Type::Invalid);
    }

    // Finally, preload all color values.
    //
    // This is more oriented towards multi-theme packages, in which this can
    // help us load themes faster, but it will certainly benefit single-theme
    // packages as well.
    try
    {
        dom::object colors = GetParsedJsonData("colors.json");
        if (mRecognizedColors.size() > 0)
        {
            for (const auto& recognizedColor : mRecognizedColors)
            {
                mColors[recognizedColor] = colors[recognizedColor];
            }
        } else
        {
            for (const auto& color : colors)
            {
                mColors[color.key] = color.value;
            }
        }
    } catch (const simdjson_error&)
    {
        ClosePackage();
        throw ArchiveError(ArchiveError::Type::Invalid);
    } catch (const ArchiveError& err)
    {
        // If we reach here, it means colors.json wasn't found. This is only an
        // issue if the package is a single-theme package
        if (!mIsMultiThemePackage)
        {
            throw ArchiveError(ArchiveError::Type::Invalid);
        }
    }*/
}

void ThemePackage::ClosePackage()
{
    if (mPackageArchive)
    {
        archive_read_close(mPackageArchive);
        archive_read_free(mPackageArchive);
    }

    mPackageArchive = nullptr;

    mColors.clear();
    mSubthemes.clear();
    mRecognizedColors.clear();
    mRecognizedBitmaps.clear();
}

void ThemePackage::SetRecognizedResources(
    const ThemeResourceList& recognizedColors,
    const ThemeResourceList& recognizedBitmaps
)
{
    mRecognizedColors = recognizedColors;
    mRecognizedBitmaps = recognizedBitmaps;
}

Theme ThemePackage::LoadTheme(const std::string& theme)
{
    // Precondition: the package must be open first
    if (!IsOpen()) throw InvalidState();

    // TODO: Finish the LoadTheme() rewrite using simdjson
    return {};
}

bool ThemePackage::IsMultiThemePackage() const
{
    if (!IsOpen()) throw InvalidState();

    return mIsMultiThemePackage;
}
