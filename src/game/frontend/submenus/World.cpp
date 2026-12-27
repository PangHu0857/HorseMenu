#include "World.hpp"

#include "World/Shows.hpp"
#include "World/Weather.hpp"
#include "core/commands/Commands.hpp"
#include "core/commands/HotkeySystem.hpp"
#include "core/commands/LoopedCommand.hpp"
#include "core/frontend/Translator.hpp"
#include "game/backend/FiberPool.hpp"
#include "game/backend/ScriptMgr.hpp"
#include "game/backend/Self.hpp"
#include "game/frontend/items/Items.hpp"
#include "game/rdr/Natives.hpp"
#include "game/rdr/Pools.hpp"

#include <game/rdr/Natives.hpp>
#include <rage/fwBasePool.hpp>
#include <rage/pools.hpp>


namespace YimMenu::Submenus
{
	void DisplayCurrentDate()
	{
		auto hours      = CLOCK::GET_CLOCK_HOURS();
		auto minutes    = CLOCK::GET_CLOCK_MINUTES();
		auto seconds    = CLOCK::GET_CLOCK_SECONDS();
		auto dayOfWeek  = CLOCK::GET_CLOCK_DAY_OF_WEEK();
		auto dayOfMonth = CLOCK::GET_CLOCK_DAY_OF_MONTH();
		auto month      = CLOCK::GET_CLOCK_MONTH();
		auto year       = CLOCK::GET_CLOCK_YEAR();

		const char* daysOfWeek[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
		const char* months[] = {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"};

		std::string dayOfWeekStr = TR(daysOfWeek[dayOfWeek]);
		std::string monthStr     = TR(months[month]);

		std::string dateString = std::format("{}, {} {}, {}", dayOfWeekStr, monthStr, dayOfMonth, year);
		std::string time       = std::format("{:02}:{:02}:{:02}", hours, minutes, seconds);

		ImGui::Text("%s: %s", TR("Date").c_str(), dateString.c_str());
		ImGui::Text("%s: %s", TR("Time").c_str(), time.c_str());
	}

	World::World() :
	    Submenu::Submenu("World")
	{
		auto main    = std::make_shared<Category>("Main");
		auto weather = std::make_shared<Category>("Weather");
		auto shows   = std::make_shared<Category>("Shows");
		auto time    = std::make_shared<Category>("Time");


		time->AddItem(std::make_shared<ImGuiItem>([] {
			static int hour, minute, second;
			static bool freeze;

			DisplayCurrentDate();

			ImGui::SliderInt(TR_ID("Hour").c_str(), &hour, 0, 23);
			ImGui::SliderInt(TR_ID("Minute").c_str(), &minute, 0, 59);
			ImGui::SliderInt(TR_ID("Second").c_str(), &second, 0, 59);
			ImGui::Checkbox(TR_ID("Freeze").c_str(), &freeze);
			if (ImGui::Button(TR_ID("Change Time").c_str()))
			{
				FiberPool::Push([] {
					ChangeTime(hour, minute, second, 0, freeze);
				});
			}
			if (ImGui::Button(TR_ID("Restore").c_str()))
			{
				FiberPool::Push([] {
					NETWORK::_NETWORK_CLEAR_CLOCK_OVERRIDE_OVERTIME(0);
				});
			}
		}));


		weather->AddItem(std::make_shared<ImGuiItem>([] {
			static const char* current_weather = WeatherTypes[0]; // Default weather
			if (ImGui::BeginCombo(TR_ID("Weather Types").c_str(), TR(current_weather).c_str()))
			{
				for (auto& weather_type : WeatherTypes)
				{
					bool is_selected = (current_weather == weather_type);
					if (ImGui::Selectable(TR_ID(weather_type).c_str(), is_selected))
					{
						current_weather = weather_type;
						FiberPool::Push([=] {
							ChangeWeather(weather_type);
						});
					}
					if (is_selected)
						ImGui::SetItemDefaultFocus();
				}
				ImGui::EndCombo();
			}
			if (ImGui::Button(TR_ID("Restore").c_str()))
			{
				FiberPool::Push([] {
					MISC::CLEAR_OVERRIDE_WEATHER();
				});
			}
		}));





		auto poolCounter = std::make_shared<ImGuiItem>([] {
			if (GetPedPool())
				ImGui::Text("%s: %d/%d",
				    TR("Peds").c_str(), GetPedPool()->m_Size - GetPedPool()->GetNumFreeSlots(), GetPedPool()->m_Size);
			if (GetVehiclePool())
				ImGui::Text("%s: %d/%d",
				    TR("Vehicles").c_str(),
				    GetVehiclePool()->m_Size - GetVehiclePool()->GetNumFreeSlots(),
				    GetVehiclePool()->m_Size);
			if (GetObjectPool())
				ImGui::Text("%s: %d/%d",
				    TR("Objects").c_str(),
				    GetObjectPool()->m_Size - GetObjectPool()->GetNumFreeSlots(),
				    GetObjectPool()->m_Size);
		});

		auto killPeds = std::make_shared<Group>("Kill", 1);
		killPeds->AddItem(std::make_shared<CommandItem>("killallpeds"_J));
		killPeds->AddItem(std::make_shared<CommandItem>("killallenemies"_J));
		auto deleteOpts = std::make_shared<Group>("Delete", 1);
		deleteOpts->AddItem(std::make_shared<CommandItem>("delpeds"_J));
		deleteOpts->AddItem(std::make_shared<CommandItem>("delvehs"_J));
		deleteOpts->AddItem(std::make_shared<CommandItem>("delobjs"_J));
		auto bringOpts = std::make_shared<Group>("Bring", 1);
		bringOpts->AddItem(std::make_shared<CommandItem>("bringpeds"_J));
		bringOpts->AddItem(std::make_shared<CommandItem>("bringvehs"_J));
		bringOpts->AddItem(std::make_shared<CommandItem>("bringobjs"_J));
		auto misc = std::make_shared<Group>("Misc", 1);
		misc->AddItem(std::make_shared<BoolCommandItem>("disableguardzones"_J));


		shows->AddItem(std::make_shared<ImGuiItem>([] {
			RenderShowsMenu();
		}));


		main->AddItem(std::move(poolCounter));
		main->AddItem(std::move(killPeds));
		main->AddItem(std::move(deleteOpts));
		main->AddItem(std::move(bringOpts));
		main->AddItem(std::move(misc));

		AddCategory(std::move(main));
		AddCategory(std::move(weather));
		AddCategory(std::move(shows));
		AddCategory(std::move(time));
	}

}
