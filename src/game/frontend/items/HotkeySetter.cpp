#include "Items.hpp"
#include "core/commands/Command.hpp"
#include "core/commands/Commands.hpp"
#include "core/commands/HotkeySystem.hpp"
#include "core/frontend/Translator.hpp"

namespace YimMenu
{
	HotkeySetter::HotkeySetter(joaat_t command_id) :
	    m_Id(command_id)
	{
	}

	void HotkeySetter::Draw()
	{
		auto Command = Commands::GetCommand(m_Id);

		if (!Command)
			ImGui::TextUnformatted(TR("Unkown Command").c_str());
		else
		{
			auto& link = g_HotkeySystem.m_CommandHotkeys[Command->GetHash()];

			ImGui::Button(Translator::TranslateCommandId(Command->GetName(), Command->GetLabel()).c_str());
			link.m_BeingModified = ImGui::IsItemActive();

			if (link.m_BeingModified)
			{
				g_HotkeySystem.CreateHotkey(link.m_Chain);
			}

				ImGui::SameLine(200);
				ImGui::BeginGroup();

				if (link.m_Chain.empty())
				{
					if (link.m_BeingModified)
						ImGui::TextUnformatted(TR("Press any button...").c_str());
					else
						ImGui::TextUnformatted(TR("No Hotkey Assigned").c_str());
				}
				else
				{
					ImGui::PushItemWidth(35);
					for (auto HotkeyModifier : link.m_Chain)
					{
						char KeyLabel[32];
						strcpy(KeyLabel, g_HotkeySystem.GetHotkeyLabel(HotkeyModifier).data());
						ImGui::InputText("##keylabel", KeyLabel, 32, ImGuiInputTextFlags_ReadOnly);
						if (ImGui::IsItemClicked())
						{
							std::erase_if(link.m_Chain, [HotkeyModifier](int i) { return i == HotkeyModifier; });
							g_HotkeySystem.MarkHotkeysDirty();
						}

						ImGui::SameLine();
					}
					ImGui::PopItemWidth();

					ImGui::SameLine();
					if (ImGui::Button(TR_ID("Reassign").c_str()))
					{
						link.m_Chain.clear();
						link.m_BeingModified = true; // capture next key(s)
						g_HotkeySystem.MarkHotkeysDirty();
					}
					ImGui::SameLine();
					if (ImGui::Button(TR_ID("Clear").c_str()))
					{
						link.m_Chain.clear();
						g_HotkeySystem.MarkHotkeysDirty();
					}
				}

				ImGui::EndGroup();
			}
	}
}