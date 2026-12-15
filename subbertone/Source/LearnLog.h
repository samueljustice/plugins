#pragma once

#include "DiagnosticLog.h"

#include <cstdint>

/**
 * Events LEARN by sound writes to the diagnostic log (DiagnosticLog.h). The audio thread posts raw numbers with a
 * kind; formatLearnEvent() turns them into text later, on the log's own thread. Numbers only: no audio, no names.
 */
namespace subbertone::learn::log
{
    enum Kind : std::uint32_t
    {
        runStart = 1,     // i: run, way, audioSuite, hostOffline, hasPlayHead fields..., d: rate
        runSummary,
        reset,            // i: run, block in run, stream sample, resets in run; d: wall ms from run start
        pace,             // i: run, fast, stream sample; d: ratio
        predicted,        // i: run, stream sample, rule, sound
        confirmed,        // i: run, stream sample, attempt, sound; d: residual dB, correction ms, gain
        retried,          // i: run, stream sample, attempt; d: residual dB
        refused,          // i: run, stream sample; d: residual dB
        matched,          // i: run, stream sample, sound, request; d: position s, residual dB, second dB, ms
        searched,         // i: run, request, verdict, probe track; d: residual dB, second dB, ms
        letGo,            // i: run, stream sample, why, sound; d: residual dB, seconds held
        wait,             // i: run, what (0 search, 1 analysis), gave up; d: ms
        captureStarted,   // i: run, rule, stream sample, slot; d: selection s, floor dB, bpm
        captureEnded,     // i: run, why, stream sample; d: seconds heard
        offlineEdge,      // i: run, edges
        expectation,      // i: run, valid, rule, sound; d: start (virtual seconds)
        joined,           // i: run, blocks before, stream sample, sounding; d: seconds the run had been going
        captureProved         // i: run, accepted, stream sample; d: residual dB (a capture begun right after a gap)
    };

    enum LetGo : int { keepMiss = 0, regionEnd = 1, newRun = 2, armed = 3, loopBoundary = 4, wentQuiet = 5, selectionStart = 6 };
    enum CaptureEnd : int { selection = 0, silence = 1, cameRound = 2, stall = 3, restart = 4, newRunEnd = 5,
                            maximum = 6, offline = 7, dropout = 8 };

    void formatLearnEvent(const LogEvent& event, char* out, std::size_t size);
} // namespace subbertone::learn::log
