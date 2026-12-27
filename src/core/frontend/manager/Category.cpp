#include "Category.hpp"
#include "core/frontend/Translator.hpp"

namespace YimMenu
{
	void Category::Draw()
	{
		for (auto& item : m_Items)
			item->Draw();
	}

	int Category::GetLength()
	{
		auto translated = TR(m_Name);
		return static_cast<int>(std::max(ImGui::CalcTextSize(translated.c_str()).x + 25.0f, 75.0f));
	}
}