#pragma once
#include "core/filemgr/File.hpp"

#include <atomic>
#include <cstdint>
#include <mutex>
#include <set>
#include <string>
#include <string_view>
#include <unordered_map>

namespace YimMenu
{
	class Translator
	{
	public:
		static void Init(File file);
		static bool Reload(bool notify = false);
		static bool ExportMissing(bool notify = true);

		static bool IsEnabled();
		static void SetEnabled(bool enabled);
		static uint64_t GetVersion();

		static std::string Translate(std::string_view key);
		static std::string TranslateId(std::string_view key);
		static std::string TranslateCommandLabel(const std::string& cmdName, const std::string& fallbackLabel);
		static std::string TranslateCommandDesc(const std::string& cmdName, const std::string& fallbackDesc);
		static std::string TranslateCommandId(const std::string& cmdName, const std::string& fallbackLabel);
		static std::string GetAllLoadedText();

	private:
		static Translator& GetInstance()
		{
			static Translator instance{};
			return instance;
		}

		bool LoadFromFile(const std::filesystem::path& path);
		void RecordMissingLocked(std::string_view key);

		std::mutex m_Mutex;
		std::filesystem::path m_FilePath;
		std::unordered_map<std::string, std::string> m_Translations;
		std::set<std::string> m_MissingKeys;
		std::atomic<uint64_t> m_Version{1};
	};

	inline std::string TR(std::string_view key)
	{
		return Translator::Translate(key);
	}

	inline std::string TR_ID(std::string_view key)
	{
		return Translator::TranslateId(key);
	}
}
