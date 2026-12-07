#pragma once

namespace NLA::Options
{
	/// The allowed range of an option.
	struct Limit
	{
		float min;
		float max;
	};

	namespace Limits
	{
		inline constexpr Limit kSkillMultiplier{ 0.01f, 5.0f };
		/// Flat skill per time a skill was made legendary.
		inline constexpr Limit kLegendarySkillBonus{ 0.0f, 100.0f };
		/// How a fully blind shooter's Accuracy (max spread) is scaled: x1.00 is no effect, above it the spread widens, below it narrows.
		inline constexpr Limit kAccuracyBlindness{ 0.0f, 5.0f };
		/// How a fully blind shooter's Precision (focus) is scaled: x1.00 is no effect, above it the focus drops, below it grows. At x2.00 it is gone.
		inline constexpr Limit kPrecisionBlindness{ 0.0f, 2.0f };
		/// How a fully blind shooter's retarget step (concentration spells/staves) is scaled: above x1.00 the stream jumps further per step.
		inline constexpr Limit kRetargetBlindness{ 0.0f, 5.0f };
		inline constexpr Limit kSkillShotChance{ 0.0f, 1.0f };
		inline constexpr Limit kRangeMultiplier{ 0.5f, 5.0f };
		inline constexpr Limit kSpeedMultiplier{ 0.1f, 3.0f };
		inline constexpr Limit kAccuracyFactor{ 0.0f, 3.0f };
		/// The exponent of the spread radius distribution: 0.5 spreads shots evenly over the disc, higher pulls them towards the center.
		inline constexpr Limit kFocus{ 0.25f, 3.0f };
		/// The longest step between wander points as a fraction of the spread radius. 2 or more never limits it: the disc is only 2 radii wide.
		inline constexpr Limit kRetarget{ 0.05f, 2.0f };
		inline constexpr Limit kSteadyingReduction{ 0.0f, 1.0f };
		inline constexpr Limit kFatigueThreshold{ 0.0f, 10.0f };
		inline constexpr Limit kFatiguePenalty{ 0.0f, 3.0f };
		inline constexpr Limit kHalfDuration{ 0.1f, 5.0f };

		/// The lowest `to` of a skill-scaled value as a fraction of its `from`. The skill curve overshoots `to` by up to e^-saturation of the range
		/// for skill above 100, so anything lower would make the value negative there. Keep in sync with `SkillProgress`.
		inline constexpr float kMinToFromRatio = 0.061f;

		/// Narrows `limit` so that a `to` read next to the given `from` can't go negative along the skill curve.
		inline constexpr Limit ToLimit(Limit limit, float from) {
			return { std::max(limit.min, from * kMinToFromRatio), limit.max };
		}
	}
}
