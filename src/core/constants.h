#pragma once

namespace Limits {
inline constexpr int maxPort = 65'535;
inline constexpr int maxNameLength = 100;
inline constexpr int maxCategoryLength = 60;
inline constexpr int maxQuantity = 99'999;
inline constexpr int maxPriceKopecks = 99'999'999;
inline constexpr int maxJsonBytes = 16'000'000;
inline constexpr int maxUdpBytes = 60'000;
inline constexpr double minRate = 0.01;
inline constexpr double maxRate = 999'999;
}

namespace Money {
inline constexpr int minorUnitsPerMajor = 100;
}

namespace Timing {
inline constexpr int clockTickMs = 1'000;
inline constexpr int peerScanMs = 1'000;
inline constexpr int copyFeedbackMs = 1'600;
inline constexpr int notificationMs = 5'000;
inline constexpr int savedRateNoticeMs = 6'000;
inline constexpr int rateTimeoutMs = 10'000;
inline constexpr int listTimeoutMs = 30'000;
inline constexpr int editorFadeMs = 190;
inline constexpr int progressFadeMs = 320;
}
