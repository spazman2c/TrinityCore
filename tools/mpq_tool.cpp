#include "StormLib.h"

#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace
{
void Usage()
{
    std::cerr << "Usage:\n"
              << "  mpq_tool extract <archive.MPQ> <archived/path/file> <output-file>\n"
              << "  mpq_tool pack <source-dir> <output.MPQ>\n";
}

std::string ToArchivePath(fs::path const& relative)
{
    std::string value = relative.generic_string();
    for (char& c : value)
        if (c == '/')
            c = '\\';
    return value;
}

bool ExtractFile(char const* archivePath, char const* archivedName, char const* outputPath)
{
    HANDLE archive = nullptr;
    if (!SFileOpenArchive(archivePath, 0, STREAM_FLAG_READ_ONLY, &archive))
    {
        std::cerr << "Failed to open archive: " << archivePath << "\n";
        return false;
    }

    bool ok = SFileExtractFile(archive, archivedName, outputPath, 0);
    SFileCloseArchive(archive);

    if (!ok)
        std::cerr << "Failed to extract " << archivedName << " from " << archivePath << "\n";

    return ok;
}

bool PackDirectory(char const* sourceDir, char const* outputPath)
{
    fs::path root = fs::absolute(sourceDir);
    if (!fs::is_directory(root))
    {
        std::cerr << "Source directory does not exist: " << root << "\n";
        return false;
    }

    std::vector<fs::path> files;
    for (fs::recursive_directory_iterator it(root), end; it != end; ++it)
        if (it->is_regular_file())
            files.push_back(it->path());

    if (files.empty())
    {
        std::cerr << "No files to pack in: " << root << "\n";
        return false;
    }

    fs::remove(outputPath);

    HANDLE archive = nullptr;
    if (!SFileCreateArchive(outputPath, MPQ_CREATE_ARCHIVE_V1, static_cast<DWORD>(files.size() + 8), &archive))
    {
        std::cerr << "Failed to create archive: " << outputPath << "\n";
        return false;
    }

    bool ok = true;
    for (fs::path const& file : files)
    {
        std::string archivedName = ToArchivePath(fs::relative(file, root));
        if (!SFileAddFileEx(archive, file.string().c_str(), archivedName.c_str(),
                MPQ_FILE_REPLACEEXISTING,
                0, 0))
        {
            std::cerr << "Failed to add " << file << " as " << archivedName << "\n";
            ok = false;
            break;
        }
    }

    SFileCloseArchive(archive);
    return ok;
}
}

int main(int argc, char** argv)
{
    if (argc < 2)
    {
        Usage();
        return 2;
    }

    std::string command = argv[1];
    if (command == "extract")
    {
        if (argc != 5)
        {
            Usage();
            return 2;
        }

        return ExtractFile(argv[2], argv[3], argv[4]) ? 0 : 1;
    }

    if (command == "pack")
    {
        if (argc != 4)
        {
            Usage();
            return 2;
        }

        return PackDirectory(argv[2], argv[3]) ? 0 : 1;
    }

    Usage();
    return 2;
}
