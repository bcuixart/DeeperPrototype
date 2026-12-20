#include "LevelFileManager.hh"

uint8_t* LoadLevelStreamFromFile(const std::string& fileName, size_t& size)
{
    size = 0;
	if (fileName.empty()) return NULL;

    std::ifstream file("assets/levels/" + fileName + ".dgl", std::ios::binary);
    if (!file.is_open())
    {
        std::cerr << "[Level] No s'ha pogut obrir el nivell: " << fileName << "\n";
        return NULL;
    }

    file.seekg(0, std::ios::end);
    const std::streampos fileSize = file.tellg();
    if (fileSize <= 0) return NULL;

    size = static_cast<size_t>(fileSize);
    file.seekg(0, std::ios::beg);

    uint8_t* stream = static_cast<uint8_t*>(malloc(size));
    if (!stream) return NULL;

    file.read(reinterpret_cast<char*>(stream), static_cast<std::streamsize>(size));
    if (file.gcount() != static_cast<std::streamsize>(size))
    {
        free(stream);
        size = 0;
        return NULL;
    }

    file.close();

    return stream;
}

bool WriteLevelStreamToFile(const std::string& fileName, const uint8_t* data, size_t size)
{
    if (fileName.empty()) return false;

    FILE* fd_write = fopen(("assets/levels/" + fileName + ".dgl").c_str(), "wb");
    if (fd_write == NULL) 
    {
        printf("Error opening file for writing: %s\n", fileName.c_str());
        return false;
    }

    if (fwrite(data, sizeof(uint8_t), size, fd_write) != size) 
    {
        printf("Error writing to file: %s\n", fileName.c_str());
        fclose(fd_write);
        return false;
    }

    fclose(fd_write);

	return true;
}