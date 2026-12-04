// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>
#include <cstdint>

namespace ew::localization {
enum class Language { English, German, Russian };
Language CurrentLanguage() noexcept;
void SetLanguage(Language language) noexcept;
Language ParseLanguage(std::string_view tag) noexcept;
const char* LanguageTag(Language language) noexcept;
const char* LanguageName(Language language) noexcept;
std::size_t CatalogSize() noexcept;
bool Contains(std::string_view key) noexcept;
// The key is the original source text or an explicit key for new text.
// Returned catalog strings have static lifetime. An unknown key is returned unchanged.
const char* Translate(const char* key, Language language) noexcept;
const char* Tr(const char* key) noexcept;
// Render a canonical runtime or file-operation message using the requested language.
// Recognizes only known message forms. Names and paths are opaque UTF-8 data.
// Returns a complete string; never write translated messages into native buffers.
std::string TranslateMessage(std::string_view message, Language language);
std::string TrMessage(std::string_view message);
// Only generated labels are translated. A real instance name is opaque.
std::string FacilityDisplayName(std::string_view asset, std::string_view name, bool generated, Language language);
// New names only; never translate a stored name.
std::string NumberedSiteName(uint32_t number, Language language);
std::string FreeProjectName(const std::vector<std::string>& used, Language language);
// Visible text changes with the language. The stable ImGui suffix uses the original
// full label (or its existing ### suffix). Use only for widget labels, not plain text.
std::string Label(const char* key);
}
