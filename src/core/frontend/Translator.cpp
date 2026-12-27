#include "Translator.hpp"

#include "core/commands/BoolCommand.hpp"
#include "core/commands/Command.hpp"
#include "core/commands/Commands.hpp"
#include "core/filemgr/FileMgr.hpp"
#include "core/frontend/Notifications.hpp"
#include "core/logger/LogHelper.hpp"

#include <fstream>
#include <nlohmann/json.hpp>

namespace YimMenu
{
	namespace Features
	{
		class ChineseUICommand : public BoolCommand
		{
			using BoolCommand::BoolCommand;

			virtual void OnEnable() override
			{
				Translator::SetEnabled(true);
			}

			virtual void OnDisable() override
			{
				Translator::SetEnabled(false);
			}
		};

		class ReloadTranslationsCommand : public Command
		{
			using Command::Command;

			virtual void OnCall() override
			{
				Translator::Reload(true);
			}
		};

		class ExportMissingTranslationsCommand : public Command
		{
			using Command::Command;

			virtual void OnCall() override
			{
				Translator::ExportMissing(true);
			}
		};

		static ChineseUICommand _ChineseUI{"chineseui", "Traditional Chinese UI", "Enable Traditional Chinese interface (loads zh_TW.json from %APPDATA%\\HorseMenu)", true};
		static ReloadTranslationsCommand _ReloadTranslations{"reloadtranslations", "Reload Translations", "Reload zh_TW.json without restarting the game"};
		static ExportMissingTranslationsCommand _ExportMissingTranslations{"exportmissingtranslations", "Export Missing Translations", "Export untranslated UI text keys to zh_TW_missing.json"};
	}

	void Translator::Init(File file)
	{
		auto& inst = GetInstance();
		{
			std::lock_guard<std::mutex> lock(inst.m_Mutex);
			inst.m_FilePath = file.Path();
		}
		Reload(false);
	}

	bool Translator::LoadFromFile(const std::filesystem::path& path)
	{
		try
		{
			if (!std::filesystem::exists(path))
			{
				LOG(WARNING) << "Translation file not found: " << path.string();
				return false;
			}

			std::ifstream ifs(path, std::ios::binary);
			if (!ifs.is_open())
			{
				LOG(WARNING) << "Failed to open translation file: " << path.string();
				return false;
			}

			nlohmann::json j = nlohmann::json::parse(ifs, nullptr, true, true);
			std::unordered_map<std::string, std::string> loaded;

			if (j.is_object())
			{
				for (auto& [k, v] : j.items())
				{
					if (v.is_string())
					{
						loaded[k] = v.get<std::string>();
					}
					else if (k == "commands" && v.is_object())
					{
						for (auto& [cmdName, cmdObj] : v.items())
						{
							if (cmdObj.is_object())
							{
								if (cmdObj.contains("label") && cmdObj["label"].is_string())
									loaded["cmd." + cmdName + ".label"] = cmdObj["label"].get<std::string>();
								if (cmdObj.contains("desc") && cmdObj["desc"].is_string())
									loaded["cmd." + cmdName + ".desc"] = cmdObj["desc"].get<std::string>();
							}
						}
					}
					else if (v.is_object())
					{
						for (auto& [subK, subV] : v.items())
						{
							if (subV.is_string())
								loaded[subK] = subV.get<std::string>();
						}
					}
				}
			}

			{
				std::lock_guard<std::mutex> lock(m_Mutex);
				m_Translations = std::move(loaded);
				m_MissingKeys.clear();
			}
			m_Version.fetch_add(1, std::memory_order_relaxed);
			LOG(INFO) << "Loaded " << m_Translations.size() << " translation entries from " << path.string();
			return true;
		}
		catch (const std::exception& e)
		{
			LOG(WARNING) << "Failed to parse translation file " << path.string() << ": " << e.what();
			return false;
		}
	}

	bool Translator::Reload(bool notify)
	{
		auto& inst = GetInstance();
		std::filesystem::path primary;
		{
			std::lock_guard<std::mutex> lock(inst.m_Mutex);
			primary = inst.m_FilePath;
		}

		bool ok = false;
		if (!primary.empty() && std::filesystem::exists(primary))
		{
			ok = inst.LoadFromFile(primary);
		}
		else
		{
			auto fallback = FileMgr::GetProjectFile("./translations/zh_TW.json").Path();
			if (std::filesystem::exists(fallback))
				ok = inst.LoadFromFile(fallback);
		}

		if (notify)
		{
			if (ok)
				Notifications::Show(Translate("Terminus"), Translate("Translations reloaded successfully"), NotificationType::Success);
			else
				Notifications::Show(Translate("Terminus"), Translate("Failed to load zh_TW.json (place it in %APPDATA%\\HorseMenu)"), NotificationType::Warning);
		}
		return ok;
	}

	bool Translator::ExportMissing(bool notify)
	{
		auto& inst = GetInstance();
		nlohmann::json j = nlohmann::json::object();
		size_t count = 0;

		{
			std::lock_guard<std::mutex> lock(inst.m_Mutex);
			for (const auto& key : inst.m_MissingKeys)
			{
				j[key] = key;
				count++;
			}
		}

		try
		{
			auto outFile = FileMgr::GetProjectFile("./zh_TW_missing.json");
			std::ofstream ofs(outFile.Path(), std::ios::binary | std::ios::trunc);
			if (!ofs.is_open())
				return false;
			ofs << j.dump(2);
			ofs.close();

			if (notify)
				Notifications::Show(Translate("Terminus"), std::format("{} ({})", Translate("Exported missing translations to zh_TW_missing.json"), count), NotificationType::Info);
			return true;
		}
		catch (...)
		{
			return false;
		}
	}

	bool Translator::IsEnabled()
	{
		return Features::_ChineseUI.GetState();
	}

	void Translator::SetEnabled(bool)
	{
		GetInstance().m_Version.fetch_add(1, std::memory_order_relaxed);
	}

	uint64_t Translator::GetVersion()
	{
		return GetInstance().m_Version.load(std::memory_order_relaxed);
	}

	void Translator::RecordMissingLocked(std::string_view key)
	{
		if (key.empty() || key.size() > 256)
			return;
		if (key.starts_with("##"))
			return;
		if (m_MissingKeys.size() < 4096)
			m_MissingKeys.emplace(key);
	}

	std::string Translator::Translate(std::string_view key)
	{
		if (key.empty() || !IsEnabled())
			return std::string(key);

		auto& inst = GetInstance();
		std::lock_guard<std::mutex> lock(inst.m_Mutex);
		auto it = inst.m_Translations.find(std::string(key));
		if (it != inst.m_Translations.end() && !it->second.empty())
			return it->second;

		inst.RecordMissingLocked(key);
		return std::string(key);
	}

	std::string Translator::TranslateId(std::string_view key)
	{
		if (key.empty())
			return {};

		auto hashPos = key.find("##");
		if (hashPos != std::string_view::npos)
		{
			auto visible = key.substr(0, hashPos);
			auto suffix  = key.substr(hashPos);
			if (visible.empty())
				return std::string(key);
			auto tr = Translate(visible);
			return tr + std::string(suffix);
		}

		if (!IsEnabled())
			return std::string(key);

		auto tr = Translate(key);
		if (tr == key)
			return std::string(key);

		return tr + "###" + std::string(key);
	}

	std::string Translator::TranslateCommandLabel(const std::string& cmdName, const std::string& fallbackLabel)
	{
		if (!IsEnabled())
			return fallbackLabel;

		auto& inst = GetInstance();
		std::string cmdKey = "cmd." + cmdName + ".label";
		{
			std::lock_guard<std::mutex> lock(inst.m_Mutex);
			auto it = inst.m_Translations.find(cmdKey);
			if (it != inst.m_Translations.end() && !it->second.empty())
				return it->second;
			auto it2 = inst.m_Translations.find(fallbackLabel);
			if (it2 != inst.m_Translations.end() && !it2->second.empty())
				return it2->second;
			inst.RecordMissingLocked(fallbackLabel);
		}
		return fallbackLabel;
	}

	std::string Translator::TranslateCommandDesc(const std::string& cmdName, const std::string& fallbackDesc)
	{
		if (!IsEnabled() || fallbackDesc.empty())
			return fallbackDesc;

		auto& inst = GetInstance();
		std::string cmdKey = "cmd." + cmdName + ".desc";
		{
			std::lock_guard<std::mutex> lock(inst.m_Mutex);
			auto it = inst.m_Translations.find(cmdKey);
			if (it != inst.m_Translations.end() && !it->second.empty())
				return it->second;
			auto it2 = inst.m_Translations.find(fallbackDesc);
			if (it2 != inst.m_Translations.end() && !it2->second.empty())
				return it2->second;
			inst.RecordMissingLocked(fallbackDesc);
		}
		return fallbackDesc;
	}

	std::string Translator::TranslateCommandId(const std::string& cmdName, const std::string& fallbackLabel)
	{
		auto tr = TranslateCommandLabel(cmdName, fallbackLabel);
		return tr + "###cmd_" + cmdName;
	}

	std::string Translator::GetAllLoadedText()
	{
		auto& inst = GetInstance();
		std::lock_guard<std::mutex> lock(inst.m_Mutex);
		std::string result;
		result.reserve(16384);
		for (const auto& [k, v] : inst.m_Translations)
		{
			result += v;
		}
		return result;
	}
}
