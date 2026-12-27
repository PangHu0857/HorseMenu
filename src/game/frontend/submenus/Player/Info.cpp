#include "Info.hpp"
#include "core/frontend/Notifications.hpp"
#include "core/frontend/Translator.hpp"
#include "game/backend/FiberPool.hpp"
#include "game/backend/Players.hpp"
#include "game/backend/PlayerDatabase.hpp"
#include "game/backend/Self.hpp"
#include "game/features/Features.hpp"
#include "game/rdr/Natives.hpp"
#include "game/rdr/Network.hpp"

#include <network/rlGamerInfo.hpp>

#include "core/commands/Commands.hpp"
#include "core/commands/BoolCommand.hpp"

namespace YimMenu::Submenus
{
	std::string BuildIPStr(int field1, int field2, int field3, int field4)
	{
		std::ostringstream oss;
		oss << field1 << '.' << field2 << '.' << field3 << '.' << field4;
		return oss.str();
	}

	std::shared_ptr<Category> BuildInfoMenu()
	{
		auto menu = std::make_shared<Category>("Info");

		auto teleportGroup      = std::make_shared<Group>("Teleport");
		auto playerOptionsGroup = std::make_shared<Group>("Info");

		playerOptionsGroup->AddItem(std::make_shared<ImGuiItem>([] {
			if (Players::GetSelected().IsValid())
			{
				ImGui::Text(Players::GetSelected().GetName());
				ImGui::Checkbox(TR_ID("Spectate").c_str(), &YimMenu::g_Spectating);
				ImGui::Checkbox(TR_ID("Block Explosions").c_str(), &Players::GetSelected().GetData().m_BlockExplosions);
				ImGui::Checkbox(TR_ID("Block Particles").c_str(), &Players::GetSelected().GetData().m_BlockParticles);
				if (ImGui::Checkbox(TR_ID("Ghost Mode").c_str(), &Players::GetSelected().GetData().m_GhostMode))
				{
					if (Players::GetSelected().GetData().m_GhostMode)
					{
						// on enabling ghost mode manually, send a stronger detach burst (ped/mount/vehicle) to the selected player
						FiberPool::Push([] {
							if (!Players::GetSelected().IsValid()) return;
							auto dst = Players::GetSelected();
							int pedId = -1, mountId = -1, vehicleId = -1;
							if (Self::GetPed() && Self::GetPed().IsValid()) pedId = Self::GetPed().GetNetworkObjectId();
							if (Self::GetMount() && Self::GetMount().IsValid()) mountId = Self::GetMount().GetNetworkObjectId();
							if (Self::GetVehicle() && Self::GetVehicle().IsValid()) vehicleId = Self::GetVehicle().GetNetworkObjectId();
							try {
								if (pedId != -1)     Network::ForceRemoveNetworkEntity(pedId, -1, false, dst);
								if (mountId != -1)    Network::ForceRemoveNetworkEntity(mountId, -1, false, dst);
								if (vehicleId != -1)  Network::ForceRemoveNetworkEntity(vehicleId, -1, false, dst);
							} catch (...) {
								LOG(WARNING) << "GhostMode detach burst failed; continuing";
							}
						});
					}
				}

					{
						bool prev_logging = Players::GetSelected().GetData().m_Logging;
						if (ImGui::Checkbox(TR_ID("Logging").c_str(), &Players::GetSelected().GetData().m_Logging))
						{
							bool now_logging = Players::GetSelected().GetData().m_Logging;
							if (!prev_logging && now_logging)
							{
								bool any_other = false;
								auto sel_id = Players::GetSelected().GetId();
								for (auto& [idx, ply] : Players::GetPlayers())
								{
									if (idx != sel_id && ply.GetData().m_Logging) { any_other = true; break; }
								}
								if (!any_other)
								{
									auto enable_by_label = [](const char* label) -> bool {
										for (auto* bc : Commands::GetBoolCommands())
										{
											if (bc->GetLabel() == label && !bc->GetState())
											{
												bc->SetState(true);
												return true;
											}
										}
										return false;
									};
									bool enabled_any = false;
									enabled_any |= enable_by_label("Log Incoming Clones");
									enabled_any |= enable_by_label("Log Network Events");
									enabled_any |= enable_by_label("Log Script Events");
									enabled_any |= enable_by_label("Log Packets");
									if (enabled_any) Players::SetLoggingAutoEnabled(true);
								}
							}
							else if (prev_logging && !now_logging)
							{
								bool any_other = false;
								auto sel_id = Players::GetSelected().GetId();
								for (auto& [idx, ply] : Players::GetPlayers())
								{
									if (idx != sel_id && ply.GetData().m_Logging) { any_other = true; break; }
								}
								if (!any_other && Players::IsLoggingAutoEnabled())
								{
									auto startsWithLog = [](const std::string& s) {
										return s.size() >= 3 && (s[0] == 'l' || s[0] == 'L') && (s[1] == 'o' || s[1] == 'O') && (s[2] == 'g' || s[2] == 'G');
									};
									for (auto* bc : Commands::GetBoolCommands())
									{
										const auto& n = bc->GetName();
										const auto& l = bc->GetLabel();
										if ((startsWithLog(n) || startsWithLog(l)) && bc->GetState())
											bc->SetState(false);
									}
									Players::SetLoggingAutoEnabled(false);
								}
							}
						}
					}


				ImGui::Text("%s: %d", TR("Rank").c_str(), Players::GetSelected().GetRank());

				if (Players::GetSelected().GetPed())
				{
					auto health    = Players::GetSelected().GetPed().GetHealth();
					auto maxHealth = Players::GetSelected().GetPed().GetMaxHealth();
					std::string healthStr = std::format("{}: {}/{} ({:.2f}%)", TR("HP"), health, maxHealth, (float)health / maxHealth * 100.0f);
					ImGui::Text("%s", healthStr.c_str());

					auto coords = Players::GetSelected().GetPed().GetPosition();
					ImGui::Text("%s: %.2f, %.2f, %.2f", TR("Coords").c_str(), coords.x, coords.y, coords.z);

					auto distance = Players::GetSelected().GetPed().GetPosition().GetDistance(Self::GetPed().GetPosition());
					ImGui::Text("%s: %.2f", TR("Distance").c_str(), distance);
				}
				else
				{
					ImGui::TextUnformatted(TR("Ped missing or deleted").c_str());
				}

				auto rid        = Players::GetSelected().GetGamerInfo()->m_GamerHandle.m_RockstarId;
				auto rid1       = Players::GetSelected().GetRID();
				bool spoofedRid = (rid != rid1);

				if (!spoofedRid)
				{
					std::string ridStr = std::to_string(rid1);

					ImGui::Text("RID:");
					ImGui::SameLine();
					if (ImGui::Button(std::to_string(rid1).c_str()))
					{
						ImGui::SetClipboardText(std::to_string(rid1).c_str());
					}
				}
				else
				{
					std::string spoofedRidStr = std::to_string(rid);
					std::string ridStr        = std::to_string(rid1);

					ImGui::Text("Spoofed RID:");
					ImGui::SameLine();
					if (ImGui::Button(spoofedRidStr.c_str()))
					{
						ImGui::SetClipboardText(spoofedRidStr.c_str());
					}

					ImGui::Text("Real RID:");
					ImGui::SameLine();
					if (ImGui::Button(ridStr.c_str()))
					{
						ImGui::SetClipboardText(ridStr.c_str());
					}
				}

				auto ip        = Players::GetSelected().GetExternalAddress();
				auto ip2        = Players::GetSelected().GetAddress()->m_external_ip;
				auto ip1       = Players::GetSelected().GetGamerInfo()->m_ExternalAddress;
				bool spoofedIp = (ip.m_packed != ip1.m_packed);

				auto addr2 = BuildIPStr(ip2.m_field1, ip2.m_field2, ip2.m_field3, ip2.m_field4);

				ImGui::Text("Endpoint IP Address:");
				ImGui::SameLine();
				if (ImGui::Button(addr2.c_str()))
				{
					ImGui::SetClipboardText(addr2.c_str());
				}

				if (!spoofedIp)
				{
					auto ipStr = BuildIPStr(ip.m_field1, ip.m_field2, ip.m_field3, ip.m_field4);

					ImGui::Text("IP Address:");
					ImGui::SameLine();
					if (ImGui::Button(ipStr.c_str()))
					{
						ImGui::SetClipboardText(ipStr.c_str());
					}
				}
				else
				{
					auto spoofedIpStr = BuildIPStr(ip1.m_field1, ip1.m_field2, ip1.m_field3, ip1.m_field4);
					auto realIpStr    = BuildIPStr(ip.m_field1, ip.m_field2, ip.m_field3, ip.m_field4);

					ImGui::Text("Spoofed IP Address:");
					ImGui::SameLine();
					if (ImGui::Button(spoofedIpStr.c_str()))
					{
						ImGui::SetClipboardText(spoofedIpStr.c_str());
					}

					ImGui::Text("Real IP Address:");
					ImGui::SameLine();
					if (ImGui::Button(realIpStr.c_str()))
					{
						ImGui::SetClipboardText(realIpStr.c_str());
					}
				}

				if (ImGui::Button(TR_ID("View SC Profile").c_str()))
					FiberPool::Push([] {
						uint64_t handle[18];
						NETWORK::NETWORK_HANDLE_FROM_PLAYER(Players::GetSelected().GetId(), (Any*)&handle);
						NETWORK::NETWORK_SHOW_PROFILE_UI((Any*)&handle);
					});
				ImGui::SameLine();
				if (ImGui::Button(TR_ID("Add Friend").c_str()))
					FiberPool::Push([] {
						uint64_t handle[18];
						NETWORK::NETWORK_HANDLE_FROM_PLAYER(Players::GetSelected().GetId(), (Any*)&handle);
						NETWORK::NETWORK_ADD_FRIEND((Any*)&handle, "");
					});
				ImGui::SameLine();
				if (ImGui::Button(TR_ID("Add to Database").c_str()))
				{
					auto plyr = Players::GetSelected();
					g_PlayerDatabase->AddPlayer(plyr.GetRID(), plyr.GetName());
				}

				if (ImGui::Button(TR_ID("More Info").c_str()))
					ImGui::OpenPopup(TR_ID("More Info").c_str());

				ImGui::SetNextWindowPos(ImVec2(ImGui::GetIO().DisplaySize.x * 0.5f, ImGui::GetIO().DisplaySize.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
				if (ImGui::BeginPopupModal(TR_ID("More Info").c_str(), nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_Modal | ImGuiWindowFlags_AlwaysAutoResize))
				{
					ImGui::Text("%s: %s", TR("Language").c_str(), g_LanguageMap[Players::GetSelected().GetLanguage()].c_str());

					auto honor = Players::GetSelected().GetHonor();
					std::string honorLevel;

					if (honor >= 0 && honor <= 7)
					{
						honorLevel = TR("Low");
					}
					else if (honor > 7 && honor <= 10)
					{
						honorLevel = TR("Moderate");
					}
					else if (honor > 10 && honor <= 15)
					{
						honorLevel = TR("High");
					}
					else
					{
						honorLevel = TR("Invalid");
					}

					honorLevel += " (" + std::to_string(honor) + "/15)";
					ImGui::Text("%s: %s", TR("Honor").c_str(), honorLevel.c_str());

					std::string model = std::format("0x{:08X}", (joaat_t)Players::GetSelected().GetPed().GetModel());
					ImGui::Text("%s: %s", TR("Model").c_str(), model.c_str());
					ImGui::SameLine();
					if (ImGui::Button(TR_ID("Copy").c_str()))
						ImGui::SetClipboardText(model.c_str());

					if (auto it = g_DistrictMap.find(Players::GetSelected().GetDistrict()); it != g_DistrictMap.end())
						ImGui::Text("%s: %s", TR("District").c_str(), it->second.c_str());

					if (auto it = g_RegionMap.find(Players::GetSelected().GetRegion()); it != g_RegionMap.end())
						ImGui::Text("%s: %s", TR("Region").c_str(), it->second.c_str());

					auto internalIp = Players::GetSelected().GetInternalAddress();
					ImGui::Text("%s: %s", TR("Internal IP").c_str(),
					    std::format("{}.{}.{}.{}:{}",
					        static_cast<int>(internalIp.m_field1),
					        static_cast<int>(internalIp.m_field2),
					        static_cast<int>(internalIp.m_field3),
					        static_cast<int>(internalIp.m_field4),
					        Players::GetSelected().GetInternalPort())
					        .c_str());

					auto relayIp = Players::GetSelected().GetRelayAddress();
					ImGui::Text("%s: %s", TR("Relay IP").c_str(),
					    std::format("{}.{}.{}.{}:{}",
					        static_cast<int>(relayIp.m_field1),
					        static_cast<int>(relayIp.m_field2),
					        static_cast<int>(relayIp.m_field3),
					        static_cast<int>(relayIp.m_field4),
					        Players::GetSelected().GetRelayPort())
					        .c_str());


					ImGui::Text("%s: %u", TR("Connection Type").c_str(), Players::GetSelected().GetConnectionType());

					ImGui::Text("%s: %.2f", TR("Average Latency").c_str(), Players::GetSelected().GetAverageLatency());
					ImGui::Text("%s: %.2f", TR("Packet Loss").c_str(), Players::GetSelected().GetAveragePacketLoss());

					ImGui::Spacing();

					if (ImGui::Button(TR_ID("Close").c_str()) || ((!ImGui::IsWindowHovered() && !ImGui::IsAnyItemHovered()) && ImGui::IsMouseClicked(ImGuiMouseButton_Left)))
						ImGui::CloseCurrentPopup();

					ImGui::EndPopup();
				}
			}
			else
			{
				Players::SetSelected(Self::GetPlayer());
				ImGui::TextUnformatted(TR("No players yet!").c_str());
			}
		}));

		// Core teleport actions moved to player list icons for better UX
		teleportGroup->AddItem(std::make_shared<PlayerCommandItem>("tptoplayercamp"_J));
		teleportGroup->AddItem(std::make_shared<PlayerCommandItem>("tpbehindplayer"_J));
		teleportGroup->AddItem(std::make_shared<PlayerCommandItem>("tpintovehicle"_J));
		teleportGroup->AddItem(std::make_shared<PlayerCommandItem>("tpplayertomadamnazar"_J));

		menu->AddItem(playerOptionsGroup);
		menu->AddItem(teleportGroup);

		return menu;
	}
}