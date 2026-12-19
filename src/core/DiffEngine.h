#pragma once

#include "ChangeEvent.h"
#include "Snapshot.h"

#include <string>
#include <vector>

std::vector<ChangeEvent> DiffSnapshots(const KeyNode& oldRoot, const KeyNode& newRoot,
                                       const std::wstring& rootPath);
void CountTree(const KeyNode& node, size_t& keys, size_t& values);
