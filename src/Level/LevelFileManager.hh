#ifndef LEVELFILEMANAGER_HH
#define LEVELFILEMANAGER_HH

#include <cstdint>
#include <string>
#include <vector>
#include <fstream>
#include <iostream>

uint8_t* LoadLevelStreamFromFile(const std::string& fileName, size_t& size);

bool WriteLevelStreamToFile(const std::string& fileName, const uint8_t* data, size_t size);

#endif