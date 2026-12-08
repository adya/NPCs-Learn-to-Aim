#include "DrawSpeed.h"
#include "Helpers.h"
#include "Hooking.h"
#include "SkillUsage.h"

namespace NLA::Draw
{
	float SpeedMultiplier(RE::Actor* attacker, const RE::TESObjectWEAP* weapon) {
		if (auto skillUsage = SkillUsage(weapon, attacker, kChargeTime); skillUsage) {
			return skillUsage.SkillFactor(attacker);
		}
		return 1.0f;
	}
}

namespace NLA::Draw
{
	struct PollChannelUpdateImpl_GetWeaponSpeed
	{
		static inline constexpr REL::RelocationID  relocation{ 41694, 42779 };
		static inline constexpr REL::VariantOffset offset{ 0x29, 0x29, 0x29 };
		static inline constexpr Signature          signature{ "E8 ?? ?? ?? ?? 48 8B 44 24 50" };

		static inline void pre_hook() { logger::debug("Installing draw speed skill scaling..."); }
		static inline void post_hook() { logger::info("🪝 Installed draw speed skill scaling."); }

		static float thunk(RE::ActorValueOwner* owner, RE::TESObjectWEAP* weapon, bool leftHand) {
			float vanillaSpeed = func(owner, weapon, leftHand);

			auto attacker = Actor::FromActorValueOwner(owner);
			if (!attacker || !weapon)
				return vanillaSpeed;

			if (!Weapon::IsBowOrCrossbow(weapon->GetWeaponType()))
				return vanillaSpeed;

			return vanillaSpeed * SpeedMultiplier(attacker, weapon);
		}

		static inline REL::Relocation<decltype(thunk)> func;
	};

	/// The arrow power is computed from how long the attack button was held, against the vanilla durations of the nock (`fArrowBowMinTime`) and the draw.
	template <typename Call>
	struct ScaledHeldTime_Proxy
	{
		static float thunk(float heldSeconds, float weaponSpeed) {
			auto*       player = RE::PlayerCharacter::GetSingleton();
			const auto* equipped = player ? player->GetEquippedObject(false) : nullptr;
			const auto* weapon = equipped ? equipped->As<RE::TESObjectWEAP>() : nullptr;

			if (weapon && weapon->IsBow()) {
				heldSeconds *= SpeedMultiplier(player, weapon);
			}
			return Call::func(heldSeconds, weaponSpeed);
		}
	};

	struct Projectile_Launch_GetArrowPower
	{
		static inline constexpr REL::RelocationID  relocation{ 42928, 44108 };
		static inline constexpr REL::VariantOffset offset{ 0x604, 0x5D6, 0x604 };
		static inline constexpr Signature          signature{ "E8 ?? ?? ?? ?? F3 0F 11 83" };

		static inline void pre_hook() { logger::debug("Installing scaled arrow power check..."); }
		static inline void post_hook() { logger::info("🪝 Installed scaled arrow power check."); }

		using Proxy = ScaledHeldTime_Proxy<Projectile_Launch_GetArrowPower>;
		static inline REL::Relocation<decltype(Proxy::thunk)> func;
	};

	struct Actor_ProcessVATSAttack_GetArrowPower
	{
		static inline constexpr REL::RelocationID  relocation{ 40230, 41233 };
		static inline constexpr REL::VariantOffset offset{ 0x87C, 0x952 };

		// For VR there is no kill-cam, so we skip this hook.
		static inline constexpr REL::Module::Runtime runtime{ REL::Module::Runtime::SE | REL::Module::Runtime::AE };

		static inline constexpr VariantSignature<"E8 ?? ?? ?? ?? 48 8B 7C 24 58", "E8 ?? ?? ?? ?? 0F 2F 05 ?? ?? ?? ??">
			signature;

		static inline void pre_hook() { logger::debug("Installing scaled ranged kill-cam arrow power check..."); }
		static inline void post_hook() { logger::info("🪝 Installed scaled ranged kill-cam arrow power check."); }

		using Proxy = ScaledHeldTime_Proxy<Actor_ProcessVATSAttack_GetArrowPower>;
		static inline REL::Relocation<decltype(Proxy::thunk)> func;
	};

	/// Vanilla binds only the bow draw clips to the weapon speed, so nocking and recovery after the release are sped up here.
	struct ClipGenerator_Update
	{
		using Target = RE::hkbClipGenerator;

		static inline constexpr std::size_t index{ 0x5 };

		static inline void pre_hook() { logger::debug("Installing bow nock and release speed scaling..."); }
		static inline void post_hook() { logger::info("🪝 Installed bow nock and release speed scaling."); }

		static void thunk(RE::hkbClipGenerator* clip, const RE::hkbContext& context, float timestep) {
			if (IsNockOrRelease(clip) && !HasBoundSpeed(clip)) {
				timestep *= BowSpeedMultiplier(context);
			}
			func(clip, context, timestep);
		}

		static inline REL::Relocation<decltype(thunk)> func;

	private:
		static bool IsNockOrRelease(const RE::hkbClipGenerator* clip) {
			static constexpr std::array names{
				"Bow_DrawNock"sv,
				"Bow_DrawNock_QuickShot"sv,
				"Bow_Release"sv,
				"SneakBow_DrawNock"sv,
				"SneakBow_DrawNock_QuickShot"sv,
				"SneakBow_Release"sv
			};
			const char* name = clip->name.data();
			return name && std::ranges::find(names, std::string_view{ name }) != names.end();
		}

		/// A behavior mod that drives the clip's speed itself is left in charge, so that the speed isn't applied twice.
		static bool HasBoundSpeed(const RE::hkbClipGenerator* clip) {
			const auto* set = clip->variableBindingSet.get();
			return set && std::ranges::any_of(set->bindings, [](const auto& binding) {
					   const char* path = reinterpret_cast<const RE::hkStringPtr&>(binding).data();
					   return path && path == "playbackSpeed"sv;
				   });
		}

		static float BowSpeedMultiplier(const RE::hkbContext& context) {
			if (!context.character)
				return 1.0f;

			const auto* graph = reinterpret_cast<const RE::BShkbAnimationGraph*>(
				reinterpret_cast<std::uintptr_t>(context.character) - offsetof(RE::BShkbAnimationGraph, characterInstance));

			auto* actor = graph->holder;
			if (!actor || !actor->Is(RE::FormType::ActorCharacter))
				return 1.0f;

			const auto* equipped = actor->GetEquippedObject(false);
			const auto* weapon = equipped ? equipped->As<RE::TESObjectWEAP>() : nullptr;

			return weapon && weapon->IsBow() ? SpeedMultiplier(actor, weapon) : 1.0f;
		}
	};

	void Install() {
		stl::install_hook<ClipGenerator_Update>();
		stl::install_hook<PollChannelUpdateImpl_GetWeaponSpeed>();
		stl::install_hook<Projectile_Launch_GetArrowPower>();
		stl::install_hook<Actor_ProcessVATSAttack_GetArrowPower>();
	}
}
