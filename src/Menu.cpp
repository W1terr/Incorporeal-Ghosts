// SKSE Menu Framework 3 API (https://github.com/QTR-Modding/SKSE-Menu-Framework-3-API, LGPL-2.1).
// It pulls in windows.h, so only this file includes it.
#define _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING
#pragma warning(push, 0)
#include "SKSEMenuFramework.h"
#pragma warning(pop)
#undef GetObject
#undef PlaySound

#include "Menu.h"

#include "Detect.h"
#include "Forms.h"
#include "Ghosts.h"
#include "Lang.h"
#include "Poison.h"
#include "Settings.h"
#include "Yrden.h"

namespace Menu
{
	namespace
	{
		using namespace ImGuiMCP;
		using Lang::F;
		using Lang::T;

		constexpr auto  kSection = "Incorporeal Ghosts";
		constexpr float kNearby = 4096.0f;  // the status page lists ghosts this close

		const ImVec4 kGood{ 0.55f, 0.85f, 0.55f, 1.0f };
		const ImVec4 kGhostly{ 0.6f, 0.75f, 1.0f, 1.0f };
		const ImVec4 kWarn{ 1.0f, 0.65f, 0.35f, 1.0f };

		// translated label with a fixed ImGui id (it must not change with the language)
		std::string Id(const char* a_english)
		{
			return std::format("{}###{}", T(a_english), a_english);
		}

		void Hint(const char* a_english)
		{
			SameLine();
			TextDisabled("(?)");
			if (IsItemHovered()) {
				SetTooltip("%s", T(a_english));
			}
		}

		void Heading(const char* a_english)
		{
			SeparatorText(T(a_english));
		}

		void __stdcall OnFrameworkEvent(SKSEMenuFramework::Model::EventType a_type)
		{
			if (a_type == SKSEMenuFramework::Model::EventType::kCloseMenu) {
				std::scoped_lock lock(Settings::Lock());
				Settings::Save();
			}
		}

		void __stdcall RenderSettings()
		{
			std::scoped_lock lock(Settings::Lock());
			auto&            s = Settings::Get();

			Heading("Ghosts");
			Checkbox(Id("Ghosts and Wispmothers are incorporeal").c_str(), &s.enabled);
			Hint("Weapons pass through them and damaging magic does nothing, unless the weapon is a ghost weapon or the ghost stands in Yrden.");
			Checkbox(Id("Only ghosts hostile to you").c_str(), &s.onlyHostile);
			Hint("Friendly and quest ghosts (Kodlak, the Greybeards' phantom...) stay solid until they turn on you.");
			Checkbox(Id("Ghost followers too").c_str(), &s.affectFollowers);
			Checkbox(Id("Your summoned ghosts too").c_str(), &s.affectSummons);
			Hint("Ghosts you or your followers summon (Karstaag...). Ghosts your enemies summon are always incorporeal.");

			Heading("Magic");
			const char* magicNames[] = { T("Works as in vanilla"), T("Damage, drain and stagger do nothing"), T("No hostile magic works") };
			int         magic = static_cast<int>(s.magic);
			if (Combo(Id("Magic against incorporeal ghosts").c_str(), &magic, magicNames, 3)) {
				s.magic = static_cast<Settings::MagicImmunity>(magic);
			}
			Hint("Spells and shouts that would have no effect fly straight through. Fear, paralysis, Turn Undead and similar still work with the default setting. Inside Yrden everything works.");

			Heading("Ghost weapons");
			TextWrapped("%s", T("Ghostblade always hurts ghosts."));
			Checkbox(Id("Silver weapons count").c_str(), &s.silverWeapons);
			Hint("Every weapon and ammo made of silver (WeapMaterialSilver): Silver Sword, Silver Greatsword, Bloodskal Blade, modded silver weapons.");
			Checkbox(Id("Dawnbreaker counts").c_str(), &s.dawnbreaker);
			Hint("Also when a mod changes its enchantment or adds its own versions of it with the same enchantment (Zim's Immersive Artifacts...).");
			Checkbox(Id("Undead bane enchantments count").c_str(), &s.undeadBane);
			Hint("Weapons enchanted with Turn Undead (Blessed / Sanctified / Holy...), Red Eagle's Bane, Auriel's Bow.");
			Checkbox(Id("Bound weapons count").c_str(), &s.boundWeapons);
			Hint("Bound Sword, Bow, Battleaxe, Dagger and every other conjured weapon, yours and your followers'.");
			TextDisabled("%s", T("Single weapons can be switched on or off on the Weapons page."));

			Heading("Yrden");
			SliderFloat(Id("Radius").c_str(), &s.yrdenRadius, 0.5f, 2.0f, "x %.2f");
			Hint("Multiplier on the sign's circle (The Witcher Signs: 319 units).");
			SliderFloat(Id("Counts above the sign").c_str(), &s.yrdenAbove, 0.0f, 1000.0f, "%.0f");
			Hint("Wispmothers float: how high above the sign's center (in game units) a ghost still counts as inside.");
			Checkbox(Id("Ghosts take physical form inside Yrden").c_str(), &s.materialize);
			Hint("Their ghost shader comes off and they fade back to solid; when they leave the sign they turn ghostly again.");
			SliderFloat(Id("Change of form").c_str(), &s.fadeTime, 0.0f, 2.0f, "%.1f s");

			Heading("Feedback");
			Checkbox(Id("Spectral sound when an attack passes through").c_str(), &s.sound);
			Checkbox(Id("Log details (SKSE log)").c_str(), &s.debugLog);
		}

		void Verdict(bool a_ghost, const char* a_yes)
		{
			SameLine();
			if (a_ghost) {
				TextColored(kGood, "%s", T(a_yes));
			} else {
				TextDisabled("%s", T("ordinary"));
			}
		}

		void WeaponLine(const char* a_hand, RE::Actor* a_player, bool a_left)
		{
			auto* const object = a_player->GetEquippedObject(a_left);
			if (!object || !object->Is(RE::FormType::Weapon)) {
				TextDisabled("%s: -", T(a_hand));
				return;
			}
			Text("%s: %s", T(a_hand), Forms::Name(object).c_str());
			Verdict(Detect::HandHasGhostWeapon(a_player, a_left), "ghost weapon");
			if (const float left = Poison::Remaining(a_left); left > 0.0f) {
				SameLine();
				TextColored(kGhostly, "%s", F("Spectral Poison: {:.0f} s", left).c_str());
			}
		}

		void __stdcall RenderStatus()
		{
			auto* const player = RE::PlayerCharacter::GetSingleton();
			if (!player || !player->Is3DLoaded()) {
				TextDisabled("%s", T("Load a game to see the status."));
				return;
			}

			Heading("The Witcher Signs");
			if (Forms::WitcherSignsLoaded()) {
				TextColored(kGood, "%s", T("W3S.esl is loaded"));
			} else {
				TextColored(kWarn, "%s", T("W3S.esl is not loaded: no Yrden (optional), ghost weapons and Spectral Poison still work"));
			}
			const auto zones = Yrden::Zones();
			if (zones.empty()) {
				TextDisabled("%s", T("No Yrden sign is active near you"));
			}
			for (const auto& z : zones) {
				const float distance = player->GetPosition().GetDistance(z.center);
				auto        line = F("Yrden {:.0f} units away, radius {:.0f}", distance, z.radius);
				if (distance <= z.radius) {
					line = std::format("{} ({})", line, T("you are inside"));
				}
				BulletText("%s", line.c_str());
			}

			Heading("Your weapons");
			WeaponLine("Right hand", player, false);
			WeaponLine("Left hand", player, true);
			if (auto* const ammo = player->GetCurrentAmmo(); ammo) {
				Text("%s: %s", T("Ammo"), Forms::Name(ammo).c_str());
				Verdict(Detect::IsGhostAmmo(ammo), "ghost ammo");
			}

			Heading("Ghosts near you");
			int         shown = 0;
			auto* const lists = RE::ProcessLists::GetSingleton();
			if (lists) {
				for (const auto& handle : lists->highActorHandles) {
					const auto actor = handle.get();
					if (!actor || actor->IsDead() || actor->GetPosition().GetDistance(player->GetPosition()) > kNearby) {
						continue;
					}
					const auto kind = Detect::GhostKind(actor.get());
					if (kind == Detect::Kind::kNone) {
						continue;
					}
					const auto state = Ghosts::GetState(actor.get());
					Text("%s", Forms::Name(actor.get()).c_str());
					SameLine();
					TextDisabled("[%08X] (%s)", actor->GetFormID(), T(Detect::KindName(kind)));
					SameLine();
					TextColored(state == Ghosts::State::kIncorporeal                                        ? kGhostly :
								state == Ghosts::State::kInYrden || state == Ghosts::State::kRevealed ? kGood :
																										 kWarn,
						"%s", T(Ghosts::StateName(state)));
					++shown;
				}
			}
			if (shown == 0) {
				TextDisabled("%s", T("None"));
			}
		}

		// ---- the Weapons page: single weapons and ammo that hurt ghosts, or never do

		std::string Lower(std::string_view a_text)
		{
			if (a_text.empty()) {
				return {};
			}
			const int    size = static_cast<int>(a_text.size());
			std::wstring wide(static_cast<std::size_t>(MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, a_text.data(), size, nullptr, 0)), L'\0');
			if (wide.empty()) {
				std::string out(a_text);  // not UTF-8: A-Z only
				std::ranges::transform(out, out.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
				return out;
			}
			MultiByteToWideChar(CP_UTF8, 0, a_text.data(), size, wide.data(), static_cast<int>(wide.size()));
			CharLowerBuffW(wide.data(), static_cast<DWORD>(wide.size()));
			std::string out(static_cast<std::size_t>(WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()), nullptr, 0, nullptr, nullptr)), '\0');
			WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()), out.data(), static_cast<int>(out.size()), nullptr, nullptr);
			return out;
		}

		// the plugin a form comes from and its id there
		bool Identify(const RE::TESForm* a_form, std::string& a_plugin, std::uint32_t& a_id)
		{
			const auto file = a_form ? a_form->GetFile(0) : nullptr;
			if (!file) {
				return false;  // made in game
			}
			a_plugin = file->GetFilename();
			a_id = file->IsLight() ? a_form->GetFormID() & 0xFFF : a_form->GetFormID() & 0xFFFFFF;
			return true;
		}

		int RuleIndex(std::string_view a_plugin, std::uint32_t a_id)
		{
			const std::string plugin(a_plugin);
			const auto&       rules = Settings::Weapons();
			for (std::size_t i = 0; i < rules.size(); ++i) {
				if (rules[i].id == a_id && _stricmp(rules[i].plugin.c_str(), plugin.c_str()) == 0) {
					return static_cast<int>(i);
				}
			}
			return -1;
		}

		void WeaponsChanged()
		{
			Settings::SaveWeapons();
			Detect::UpdateWeaponRules();
		}

		// added with the opposite of what it is now: you add a weapon to change it
		void AddRule(const RE::TESForm* a_form, bool a_ghostNow)
		{
			Settings::WeaponRule rule;
			if (!Identify(a_form, rule.plugin, rule.id) || RuleIndex(rule.plugin, rule.id) >= 0) {
				return;
			}
			rule.name = Forms::Name(a_form);
			rule.ghost = !a_ghostNow;
			Settings::Weapons().push_back(std::move(rule));
			WeaponsChanged();
		}

		bool IsGhostItem(const RE::TESForm* a_form)
		{
			if (const auto* weapon = a_form->As<RE::TESObjectWEAP>(); weapon) {
				return Detect::IsGhostWeapon(weapon, nullptr);
			}
			return Detect::IsGhostAmmo(a_form->As<RE::TESAmmo>());
		}

		// loaded weapons and ammo whose names hold the text (at most 40)
		std::vector<const RE::TESForm*> Search(const std::string& a_text)
		{
			std::vector<const RE::TESForm*> found;
			auto* const                     handler = RE::TESDataHandler::GetSingleton();
			if (!handler || a_text.size() < 2) {
				return found;
			}
			const auto wanted = Lower(a_text);
			auto       consider = [&](const RE::TESForm* a_form) {
				const std::string_view name = a_form->GetName();
				std::string            plugin;
				std::uint32_t          id = 0;
				if (found.size() < 40 && !name.empty() && Lower(name).find(wanted) != std::string::npos && Identify(a_form, plugin, id)) {
					found.push_back(a_form);
				}
			};
			for (const auto* weapon : handler->GetFormArray<RE::TESObjectWEAP>()) {
				if (weapon && weapon->GetPlayable() && !weapon->IsBound() && weapon->GetWeaponType() != RE::WEAPON_TYPE::kHandToHandMelee) {
					consider(weapon);
				}
			}
			for (const auto* ammo : handler->GetFormArray<RE::TESAmmo>()) {
				if (ammo && ammo->GetRuntimeData().data.flags.none(RE::AMMO_DATA::Flag::kNonPlayable)) {
					consider(ammo);
				}
			}
			std::ranges::sort(found, [](const auto* a, const auto* b) { return std::string_view(a->GetName()) < std::string_view(b->GetName()); });
			return found;
		}

		// a weapon in the player's hands (or their ammo): its verdict and the button that puts it in the list
		void HandItem(const char* a_what, const RE::TESForm* a_form, bool a_ghost)
		{
			if (!a_form) {
				TextDisabled("%s: -", T(a_what));
				return;
			}
			Text("%s: %s", T(a_what), Forms::Name(a_form).c_str());
			Verdict(a_ghost, "hurts ghosts");
			std::string   plugin;
			std::uint32_t id = 0;
			if (!Identify(a_form, plugin, id)) {
				return;
			}
			SameLine();
			if (RuleIndex(plugin, id) >= 0) {
				TextDisabled("%s", T("in the list"));
			} else if (SmallButton(std::format("{}##{}", T("Add to the list"), a_what).c_str())) {
				AddRule(a_form, a_ghost);
			}
		}

		void __stdcall RenderWeapons()
		{
			std::scoped_lock                       lock(Settings::Lock());
			auto&                                  rules = Settings::Weapons();
			static char                            search[64]{};
			static std::string                     searched;
			static std::vector<const RE::TESForm*> results;

			TextWrapped("%s", T("Choose for single weapons and ammo whether they hurt ghosts. The list has the last word: a weapon in it with \"Hurts ghosts\" on always does, with it off it never does, whatever the switches on the Settings page say (silver, enchantments...). Spectral Poison works on any weapon."));

			Heading("In your hands");
			auto* const player = RE::PlayerCharacter::GetSingleton();
			if (!player || !player->Is3DLoaded()) {
				TextDisabled("%s", T("Load a game to see the status."));
			} else {
				for (const bool left : { false, true }) {
					const auto* object = player->GetEquippedObject(left);
					const auto* weapon = object ? object->As<RE::TESObjectWEAP>() : nullptr;
					if (weapon && weapon->GetWeaponType() == RE::WEAPON_TYPE::kHandToHandMelee) {
						weapon = nullptr;
					}
					const auto* entry = weapon ? player->GetEquippedEntryData(left) : nullptr;
					HandItem(left ? "Left hand" : "Right hand", weapon, weapon && Detect::IsGhostWeapon(weapon, entry ? entry->GetEnchantment() : nullptr));
				}
				if (const auto* ammo = player->GetCurrentAmmo(); ammo) {
					HandItem("Ammo", ammo, Detect::IsGhostAmmo(ammo));
				}
			}

			Heading("Weapon list");
			Hint("Hurts ghosts on: the weapon or ammo always hurts ghosts. Off: it never does, even if it is silver or has an undead bane enchantment. It counts for everyone who uses it, followers and enemies too.");
			auto* const handler = RE::TESDataHandler::GetSingleton();
			if (rules.empty()) {
				TextDisabled("%s", T("None"));
			} else if (BeginTable("weapons", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) {
				TableSetupColumn(T("Hurts ghosts"), ImGuiTableColumnFlags_WidthFixed);
				TableSetupColumn(T("Weapon"), ImGuiTableColumnFlags_WidthStretch);
				TableSetupColumn("##remove", ImGuiTableColumnFlags_WidthFixed);
				TableHeadersRow();
				for (std::size_t i = 0; i < rules.size(); ++i) {
					auto& rule = rules[i];
					PushID(static_cast<int>(i));
					TableNextRow();
					TableNextColumn();
					if (Checkbox("##ghost", &rule.ghost)) {
						WeaponsChanged();
					}
					TableNextColumn();
					const auto* form = handler ? handler->LookupForm(rule.id, rule.plugin) : nullptr;
					const auto  name = form ? Forms::Name(form) : rule.name;
					if (rule.ghost) {
						TextColored(kGood, "%s", name.c_str());
					} else {
						Text("%s", name.c_str());
					}
					SameLine();
					if (form) {
						TextDisabled("%s", std::format("{} {:06X}", rule.plugin, rule.id).c_str());
					} else {
						TextColored(kWarn, "%s", F("{} is not loaded", rule.plugin).c_str());
					}
					TableNextColumn();
					const bool removed = SmallButton("x");
					PopID();
					if (removed) {
						rules.erase(rules.begin() + static_cast<std::ptrdiff_t>(i));
						WeaponsChanged();
						break;
					}
				}
				EndTable();
			}

			Heading("Find a weapon");
			SetNextItemWidth(260.0f);
			InputTextWithHint("##search", T("part of its name"), search, sizeof(search));
			Hint("Weapons and ammo (arrows, bolts) from every loaded plugin. Added ones get the opposite of what they are now: an ordinary weapon starts as hurting ghosts, a silver one as not; switch it in the list.");
			if (searched != search) {
				searched = search;
				results = Search(searched);
			}
			if (searched.size() >= 2 && results.empty()) {
				TextDisabled("%s", T("No weapon or ammo has that in its name"));
			}
			for (std::size_t i = 0; i < results.size(); ++i) {
				const auto*   form = results[i];
				std::string   plugin;
				std::uint32_t id = 0;
				Identify(form, plugin, id);
				const bool ghost = IsGhostItem(form);
				PushID(static_cast<int>(i) + 1000);
				if (RuleIndex(plugin, id) >= 0) {
					TextDisabled("%s", T("in the list"));
				} else if (SmallButton(T("Add"))) {
					AddRule(form, ghost);
				}
				SameLine();
				Text("%s", Forms::Name(form).c_str());
				Verdict(ghost, "hurts ghosts");
				SameLine();
				TextDisabled("%s", std::format("{} {:06X}", plugin, id).c_str());
				PopID();
			}
		}

		void __stdcall RenderLanguages();

		// the sidebar pages: English name (the translation key), page, name it has in the framework now
		struct Page
		{
			const char*                              english;
			SKSEMenuFramework::Model::RenderFunction render;
			std::string                              shown;
		};
		std::array pages{
			Page{ "Settings", RenderSettings, {} },
			Page{ "Weapons", RenderWeapons, {} },
			Page{ "Status", RenderStatus, {} },
			Page{ "Language", RenderLanguages, {} },
		};

		// exported by SKSE Menu Framework 3.8+, not in its header: renames a page at runtime
		using RenameSectionFunction = bool (*)(const char* a_path, const char* a_newName);

		RenameSectionFunction RenameSection()
		{
			static const auto func = SKSEMenuFramework::Model::Internal::GetFunction<RenameSectionFunction>("RenameSection");
			return func;
		}

		void RenamePages()
		{
			if (!RenameSection()) {
				return;
			}
			for (auto& page : pages) {
				const std::string wanted = T(page.english);
				if (wanted != page.shown && RenameSection()(std::format("{}/{}", kSection, page.shown).c_str(), wanted.c_str())) {
					page.shown = wanted;
				}
			}
		}

		void __stdcall RenderLanguages()
		{
			std::scoped_lock lock(Settings::Lock());
			auto&            s = Settings::Get();

			Heading("Language");
			bool changed = false;
			if (RadioButton(Id("Same as the game").c_str(), s.language == "auto")) {
				s.language = "auto";
				changed = true;
			}
			for (const auto& language : Lang::All()) {
				if (RadioButton(language.name, s.language == language.id)) {
					s.language = language.id;
					changed = true;
				}
			}
			if (changed) {
				Lang::Set(s.language);
				Poison::ApplyNames();
				RenamePages();
			}
			Spacing();
			if (!RenameSection()) {
				TextWrapped("%s", T("The names of the pages on the left change after you restart the game."));
			}
			// without the right glyphs the framework draws "?" for every letter, so this is also shown in English
			if (const auto glyphs = Lang::Current().glyphs) {
				constexpr auto kGlyphHint = "If you see ? instead of letters: in SKSE Menu Framework open Options > Open Settings and set Character Glyphs to {}.";
				Spacing();
				TextWrapped("%s", F(kGlyphHint, glyphs).c_str());
				TextDisabled("%s", std::vformat(kGlyphHint, std::make_format_args(glyphs)).c_str());
			}
		}
	}

	void Register()
	{
		if (!SKSEMenuFramework::IsInstalled() || !GetMenuFrameworkModule()) {
			logs::info("SKSE Menu Framework is not installed: settings only through the ini");
			return;
		}
		SKSEMenuFramework::SetSection(kSection);
		for (auto& page : pages) {
			page.shown = T(page.english);
			SKSEMenuFramework::AddSectionItem(page.shown, page.render);
		}
		SKSEMenuFramework::AddEvent(OnFrameworkEvent, 0.0f);
		logs::info("SKSE Menu Framework {} found, pages added", SKSEMenuFramework::GetMenuFrameworkVersion());
	}
}
