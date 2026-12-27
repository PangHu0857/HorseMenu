#include "Items.hpp"
#include "core/commands/Command.hpp"
#include "core/commands/Commands.hpp"
#include "core/commands/ListCommand.hpp"
#include "core/frontend/Translator.hpp"
#include "core/frontend/widgets/toggle/imgui_toggle.hpp"

namespace YimMenu
{
	ListCommandItem::ListCommandItem(joaat_t id, std::optional<std::string> label_override) :
	    m_Command(Commands::GetCommand<ListCommand>(id)),
	    m_LabelOverride(label_override)
	{
	}

	void ListCommandItem::Draw()
	{
		if (!m_Command)
		{
			ImGui::Text("Unknown list!");
			return;
		}

		int current_val = m_Command->GetState();
		auto& list      = m_Command->GetList();

		std::string selectedText;
		float maxWidth = 80.0f;
		for (auto& item : list)
		{
			auto trItem = TR(item.second);
			if (item.first == current_val)
				selectedText = trItem;
			float w = ImGui::CalcTextSize(trItem.c_str()).x + 30.0f;
			if (w > maxWidth)
				maxWidth = w;
		}

		auto comboLabel = m_LabelOverride.has_value()
		    ? TR_ID(m_LabelOverride.value())
		    : Translator::TranslateCommandId(m_Command->GetName(), m_Command->GetLabel());

		ImGui::SetNextItemWidth(maxWidth);
		if (ImGui::BeginCombo(comboLabel.c_str(), selectedText.c_str()))
		{
			for (auto& el : list)
			{
				if (ImGui::Selectable(TR_ID(el.second).c_str(), el.first == current_val))
				{
					current_val = el.first;
					m_Command->SetState(el.first);
				}

				if (el.first == current_val)
				{
					ImGui::SetItemDefaultFocus();
				}
			}
			ImGui::EndCombo();
		}
	}
}