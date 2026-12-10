#pragma once
#include <Windows.h>
#include <shlobj.h>
#include <filesystem>

namespace DesktopFileAccess {
// Resolve the interactive shell's account, including over-the-shoulder elevation.
// Never grants permissions or changes an existing file/directory ACL.
std::filesystem::path knownFolder(REFKNOWNFOLDERID folder);
bool readable(const std::filesystem::path& file);
// Creates a NEW file inheriting the destination directory's permissions.
// CopyFile/MoveFile can preserve a private source ACL, so cannot be used here.
bool copyWithInheritedAccess(const std::filesystem::path& source, const std::filesystem::path& target);
std::filesystem::path stageForClipboard(const std::filesystem::path& source);
std::filesystem::path prepareClipboardFile(const std::filesystem::path& source);
}
