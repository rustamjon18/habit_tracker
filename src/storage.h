// storage.h
// Saving and loading all data to a JSON file.

#ifndef STORAGE_H
#define STORAGE_H

#include <string>

#include "data.h"

// Loads the file into 'data'. A missing file is fine (first run).
// Returns false only if the file was damaged (it is then renamed to .bak and a fresh start is used).
bool loadData(AppData& data, const std::string& filename);

// Writes everything to the file. Returns false if the file could not be written.
bool saveData(const AppData& data, const std::string& filename);

#endif
