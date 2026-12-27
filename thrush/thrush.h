/*------------------------------------------------------------------------
Copyright (C) 2001-2026  Sophia Poirier and Keith Fullerton Whitman

This file is part of Thrush.

Thrush is free software:  you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 2 of the License, or
(at your option) any later version.

Thrush is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Thrush.  If not, see <http://www.gnu.org/licenses/>.

To contact the author, use the contact form at http://destroyfx.org
------------------------------------------------------------------------*/

#pragma once

#include <vector>

#include "dfxmath.h"
#include "dfxplugin.h"
#include "dfxsmoothedvalue.h"
#include "lfo.h"
#include "temporatetable.h"


#define THRUSH_LFO_DISCONTINUITY_SMOOTHING 0  // the current implementation is quite flawed


//-------------------------------------------------------------------------------------
// these are the plugin parameters:
enum : dfx::ParameterID
{
	kDelay,
	kTempo,
	kTempoAuto,

	kLFO1TempoSync,
	kLFO1Rate_Hz,
	kLFO1Rate_Sync,
	kLFO1Depth,
	kLFO1Shape,

	kLFO2TempoSync,
	kLFO2Rate_Hz,
	kLFO2Rate_Sync,
	kLFO2Depth,
	kLFO2Shape,

	kStereoLink,
	kDelay2,

	kLFO1TempoSync2,
	kLFO1Rate2_Hz,
	kLFO1Rate2_Sync,
	kLFO1Depth2,
	kLFO1Shape2,

	kLFO2TempoSync2,
	kLFO2Rate2_Hz,
	kLFO2Rate2_Sync,
	kLFO2Depth2,
	kLFO2Shape2,

	kDryWetMix,

	kParameterCount
};


//-------------------------------------------------------------------------------------
class Thrush final : public DfxPlugin
{
public:
	Thrush(TARGET_API_BASE_INSTANCE_TYPE inInstance);

	void initialize() override;
	void cleanup() override;
	void reset() noexcept DFX_RT_ATTR override;

	void processaudio(std::span<float const* const> inAudio, std::span<float* const> outAudio, size_t inNumFrames) noexcept DFX_RT_ATTR override;
	void processparameters() noexcept DFX_RT_ATTR override;

private:
	static constexpr size_t kPresetCount = 16;
	static constexpr size_t kDelaySamplesMin = 1;
	static constexpr size_t kDelaySamplesMax = 128;
	static constexpr size_t kDelayBufferSize = kDelaySamplesMax * 2;
	static constexpr double kLFORateMin = 0.09;
	static constexpr double kLFORateMax = 21.;
	static constexpr double kLFO2DepthMin = 1.;
	static constexpr double kLFO2DepthMax = 9.;

	class ThrushLFO final : public dfx::LFO
	{
	public:
		bool isActive() const noexcept DFX_RT_ATTR
		{
			return !dfx::math::IsZero(getDepth());
		}
	private:
		friend class Thrush;	// TODO: remove
		double mRateHz {};
		double mTempoRateScalar {};
		bool mTempoSync {};
		double mEffectiveRateHz {};
	};

	void initPresets();

	void calculateEffectiveTempo() noexcept DFX_RT_ATTR;
	void calculateEffectiveRate(ThrushLFO& lfo) const noexcept DFX_RT_ATTR;
	double processLFOs(ThrushLFO& lfoLayer1, ThrushLFO& lfoLayer2) const noexcept DFX_RT_ATTR;

	// parameter values
	double mDelay_gen {}, mDelay2_gen {};
	double mUserTempoBPM {};
	dfx::SmoothedValue<float> mInputGain, mInverseGain;  // the effective states of the dry/wet mix
	bool mUseHostTempo = false, mStereoLink = false;

	ThrushLFO mLFO1, mLFO2, mLFO1_2, mLFO2_2;

	// these track the input and delay buffer positions
	size_t mInputPosition {};
	// TODO: smoothing the delay position offsets is a bit overkill because it is only really LFO
	// discontinuity points that need smoothing, and this approach causes all LFO movement to lag
	dfx::SmoothedValue<double> mDelayOffset {}, mDelayOffset2 {};
#if THRUSH_LFO_DISCONTINUITY_SMOOTHING
	size_t mOldDelayPosition {}, mOldDelayPosition2 {};
#endif
	std::vector<float> mDelayBuffer, mDelayBuffer2; // left and right channel delay buffers

	double mOneDivSR {};  // the inverse of the sampling rate

#if THRUSH_LFO_DISCONTINUITY_SMOOTHING
	float mLastSample {}, mLastSample2 {};  // TODO: these are not actually used in a stateful fashion
#endif

	dfx::TempoRateTable const mTempoRateTable;	// a table of tempo rate values
	double mCurrentTempoBPS {};	// tempo in beats per second
	bool mNeedResync {};	// true when playback has just started up again
};
