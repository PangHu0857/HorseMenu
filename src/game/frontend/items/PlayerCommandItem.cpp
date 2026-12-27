#include "Items.hpp"
#include "game/commands/PlayerCommand.hpp"
#include "core/commands/Commands.hpp"
#include "core/frontend/Translator.hpp"
#include "game/backend/FiberPool.hpp"
#include "game/backend/Players.hpp"

namespace YimMenu
{
	PlayerCommandItem::PlayerCommandItem(joaat_t id, std::optional<std::string> label_override) :
	    m_Command(Commands::GetCommand<PlayerCommand>(id)),
		m_LabelOverride(label_override)
	{
	}

	void PlayerCommandItem::Draw()
	{
		if (!m_Command)
		{
			ImGui::TextUnformatted(TR("Unknown!").c_str());
			return;
		}

		auto label = m_LabelOverride.has_value()
		    ? TR_ID(m_LabelOverride.value())
		    : Translator::TranslateCommandId(m_Command->GetName(), m_Command->GetLabel());
		if (ImGui::Button(label.c_str()))
		{
			auto cmd = m_Command; // capture by value to avoid dangling 'this'
			FiberPool::Push([cmd] {
				if (cmd && Players::GetSelected().IsValid())
					cmd->Call(Players::GetSelected());
			});
		}

		auto cmdLabel    = Translator::TranslateCommandLabel(m_Command->GetName(), m_Command->GetLabel());
		auto windowLabel = std::format("{} {}###hotkey_{}", cmdLabel, TR("Hotkey"), m_Command->GetName());

		if (ImGui::IsItemHovered())
		{
			auto desc = Translator::TranslateCommandDesc(m_Command->GetName(), m_Command->GetDescription());
			ImGui::SetTooltip("%s", desc.c_str());
			if (GetAsyncKeyState(VK_SHIFT) & 0x8000)
			{
				ImGui::OpenPopup(windowLabel.c_str());
			}
		}

		ImGui::SetNextWindowSize(ImVec2(500, 120));
		if (ImGui::BeginPopupModal(windowLabel.c_str(), nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar))
		{
			ImGui::BulletText("%s", TR("Hold the command name clicked to change its hotkey").c_str());
			ImGui::BulletText("%s", TR("Press any registered key to remove").c_str());
			ImGui::Separator();
			HotkeySetter(m_Command->GetHash()).Draw();
			ImGui::Spacing();
			if (ImGui::Button(TR_ID("Close").c_str()) || ((!ImGui::IsWindowHovered() && !ImGui::IsAnyItemHovered()) && ImGui::IsMouseClicked(ImGuiMouseButton_Left)))
				ImGui::CloseCurrentPopup();
			ImGui::EndPopup();
		}
	}
}