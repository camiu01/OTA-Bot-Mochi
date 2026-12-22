/**
 * @file i18n.cpp
 * @brief Bounded lookup with an English fallback; ASCII labels fit the bitmap font.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "i18n.h"
#include "../settings/settings.h"
static const char *const labels[][2] = {
#define UI_ROW(key, en, it) {en, it},
	UI_TRANSLATIONS(UI_ROW)
#undef UI_ROW
};
static_assert(sizeof(labels) / sizeof(labels[0]) == uint16_t(Text::Count), "Every UI key requires both translations");
/** @brief Read a translation without indexing outside its table. @param key Key. @param language Language. @return Text. */
const char *tr_language(Text key, uint8_t language) {
	return key < Text::Count ? labels[uint16_t(key)][language < 2 ? language : 0] : "?";
}
/** @brief Translate using current RAM preferences. @param key Key. @return Text. */
const char *tr(Text key) { return tr_language(key, settings_get().language); }

/** @brief Six task-based sections without consuming expression translation IDs. */
const char *tr_settings_tab(uint8_t index) {
	static const char *titles[][2] = {
		{"LOOK", "ASPETTO"}, {"DISPLAY", "DISPLAY"}, {"FACES", "FACCE"},
		{"SENSORS", "SENSORI"}, {"SOUND", "SUONI"}, {"CAR", "AUTO"}, {"SYSTEM", "SISTEMA"}
	};
	return index < 7 ? titles[index][settings_get().language == 1 ? 1 : 0] : "?";
}

/** @brief Expression labels kept in the same order as the Expression enum. */
static const Text expressions[EXPRESSION_COUNT] = {
	Text::ExprNeutral, Text::ExprHappy, Text::ExprSad, Text::ExprAngry, Text::ExprSurprised,
	Text::ExprSleepy, Text::ExprLove, Text::ExprDizzy, Text::ExprGlee, Text::ExprWorried,
	Text::ExprFocused, Text::ExprAnnoyed, Text::ExprSkeptic, Text::ExprFrustrated, Text::ExprUnimpressed,
	Text::ExprSuspicious, Text::ExprSquint, Text::ExprFurious, Text::ExprScared, Text::ExprAwe,
	Text::ExprSleepyEyes, Text::ExprSadDown, Text::ExprSadUp, Text::ExprExcited, Text::ExprTerrified,
	Text::ExprDisgusted, Text::ExprShy, Text::ExprProud, Text::ExprTired, Text::ExprGrin,
	Text::ExprPanicked, Text::ExprGlum, Text::ExprSmug, Text::ExprDeadpan, Text::ExprZombie,
	Text::ExprConfused, Text::ExprCurious, Text::ExprWink, Text::ExprWondering, Text::ExprStar,
	Text::ExprCrying, Text::ExprSwirly, Text::ExprCat, Text::ExprHalo, Text::ExprDevil,
	Text::ExprFire, Text::ExprMoon, Text::ExprSparkle, Text::ExprBolt, Text::ExprDiamond,
	Text::ExprRing, Text::ExprTarget, Text::ExprMoney, Text::ExprMildHappy, Text::ExprSmirk,
	Text::ExprPout, Text::ExprKiss, Text::ExprNervous, Text::ExprShocked, Text::ExprMelting,
	Text::ExprLazy, Text::ExprDoze, Text::ExprGroggy, Text::ExprDaydream, Text::ExprGrumpy,
	Text::ExprSassy, Text::ExprCheeky, Text::ExprFlirt, Text::ExprZen, Text::ExprMerciful,
	Text::ExprManic, Text::ExprSideEye, Text::ExprBeaming, Text::ExprMusic, Text::ExprLowBatt,
	Text::ExprPower, Text::ExprLoading, Text::ExprIdea, Text::ExprHyper, Text::ExprSquish,
	Text::ExprDerp, Text::ExprGlitch, Text::ExprTwitch, Text::ExprSneeze, Text::ExprJudge,
	Text::ExprQuestion, Text::ExprCalculating, Text::ExprCyborg, Text::ExprArcHappy,
	Text::ExprArcSad, Text::ExprSqueezed, Text::ExprTilted, Text::ExprPong, Text::ExprClockEyes,
	Text::ExprGauge, Text::ExprGlow, Text::ExprHeadlights, Text::ExprDancing,
	Text::ExprPolice, Text::ExprRain, Text::ExprGrowing, Text::ExprShrink,
	Text::ExprSwinging, Text::ExprBlinding, Text::ExprBuzzing, Text::ExprSick,
	Text::ExprSplash, Text::ExprSpraying, Text::ExprSushi, Text::ExprEnergetic,
	Text::ExprSmoke, Text::ExprMenacing, Text::ExprHello, Text::ExprDistracted,
	Text::ExprLookLeft, Text::ExprLookRight, Text::ExprLookDown, Text::ExprStargazing,
	Text::ExprMistake, Text::ExprEncouragement, Text::ExprAdore, Text::ExprLaughing,
	Text::ExprEnraged, Text::ExprTraffic, Text::ExprNeon, Text::ExprWheels,
	Text::ExprSakura, Text::ExprSamurai, Text::ExprMecha, Text::ExprBamboo,
	Text::ExprTitan, Text::ExprUpsideDown, Text::ExprUwu, Text::ExprYokai, Text::ExprTicTacToe, Text::ExprMechaMask, Text::ExprMechaBreak,
	Text::ExprHollowAnger, Text::ExprSnickering, Text::ExprHiccup, Text::ExprRetroTv, Text::ExprMechaPilot, Text::ExprComet, Text::ExprYakura, Text::ExprChineseDragon, Text::ExprAngel,
	Text::ExprHacker, Text::ExprBerserk, Text::ExprPortal, Text::ExprOrigami,
	Text::ExprGhost, Text::ExprEclipse, Text::ExprDetective, Text::ExprPixelCrash,
	Text::ExprPowerUp, Text::ExprNinja, Text::ExprAlchemist, Text::ExprMagicalGirl,
	Text::ExprMechaLock, Text::ExprSpiritSeal, Text::ExprSweatDrop, Text::ExprAnimeVein,
	Text::ExprChibiPanic, Text::ExprTsundere, Text::ExprMangaShock, Text::ExprChibiJoy,
	Text::ExprRubberBand, Text::ExprPeekaboo, Text::ExprPopcorn,
	Text::ExprSpringEyes, Text::ExprComicGlasses, Text::ExprBalloonEyes,
	Text::ExprWipers, Text::ExprTurnSignal, Text::ExprFuelLow, Text::ExprDrift, Text::ExprCarWash,
	Text::ExprParkingSensor, Text::ExprTunnel, Text::ExprGearShift, Text::ExprCheckEngine,
	Text::ExprYandere, Text::ExprNapBubble, Text::ExprGloom, Text::ExprDotEyes, Text::ExprSteamBlush,
	Text::ExprSnowfall, Text::ExprHeatwave, Text::ExprRainbow, Text::ExprThunderstorm,
	Text::ExprFoggy, Text::ExprWindy, Text::ExprHail, Text::ExprSunrise, Text::ExprTornado,
	Text::ExprFrosty, Text::ExprRamen, Text::ExprIceCream, Text::ExprCoffee, Text::ExprPizza,
	Text::ExprBubbleTea, Text::ExprDonut, Text::ExprOnigiri, Text::ExprCookie, Text::ExprBunny,
	Text::ExprFrog, Text::ExprOwl, Text::ExprPenguin, Text::ExprBee, Text::ExprFishBowl,
	Text::ExprPuppy, Text::ExprButterfly, Text::ExprShoujoStars, Text::ExprChibiCry,
	Text::ExprDetermined, Text::ExprFaint, Text::ExprKawaiiWink, Text::ExprSneaky,
	Text::ExprHypnotized, Text::ExprBrainFreeze, Text::ExprDj, Text::ExprKaraoke, Text::ExprDisco,
	Text::ExprDrumRoll, Text::ExprPartyPopper, Text::ExprBirthday, Text::ExprFireworks,
	Text::ExprMaracas, Text::ExprWifiSearch, Text::ExprDownload, Text::ExprPairing, Text::ExprCursor,
	Text::ExprErrorSign, Text::ExprSyncSpin, Text::ExprCharging, Text::ExprTyping, Text::ExprSoccer,
	Text::ExprBasketball, Text::ExprBowling, Text::ExprDiceRoll, Text::ExprFishing, Text::ExprYoyo,
	Text::ExprJuggling, Text::ExprTennis, Text::ExprUfo, Text::ExprRocket, Text::ExprPlanetRing,
	Text::ExprBlackHole, Text::ExprCrystalBall, Text::ExprWizard, Text::ExprDragonEgg,
	Text::ExprVampire, Text::ExprPumpkin, Text::ExprAstronaut
};

static_assert(uint16_t(Text::ExprNeutral) + EXPRESSION_COUNT - 1 == uint16_t(Text::ExprAstronaut),
	"Expression labels must stay contiguous to match Expression values");
static_assert(uint16_t(Text::Count) < 65535, "Text keys must stay below the reserved invalid key");

/** @brief Localize an eye expression by its stable Expression value. @param index Expression value. @return Label, or "?" when out of range. */
const char *tr_expression(uint8_t index) {
	return index < EXPRESSION_COUNT ? tr(expressions[index]) : "?";
}

/** @brief Preset display text. @param group Preset group. @param index Choice. @return Label. */
const char *tr_choice(uint8_t group, uint8_t index) {
	static const Text styles[] = {Text::Normal, Text::Mochi, Text::Bloub, Text::Trapez, Text::Anime, Text::Kitsune, Text::Drl, Text::Pixel, Text::Round, Text::Visor, Text::Kawaii};
	static const Text colors[] = {Text::White, Text::Mint, Text::Cyan, Text::Amber, Text::Pink, Text::Blue, Text::CustomColor};
	static const Text animations[] = {Text::Calm, Text::Dasai, Text::Playful};
	if (group == 0 && index < EYE_STYLE_COUNT) { return tr(styles[index]); }
	if (group == 1 && index <= COLOR_PRESETS) { return tr(colors[index]); }
	if (group == 8 && index <= COLOR_PRESETS + 1) { return index ? tr(colors[index - 1]) : tr(Text::SameAsEyes); }
	if (group == 2) { return tr_expression(index); }
	if (group == 3 && index < 3) { return tr(animations[index]); }
	if (group == 4 && index < FACE_FLOW_COUNT) {
		static const char *modes[][2] = {
			{"RETURN", "RITORNO"}, {"GROUP OF 5", "GRUPPO DI 5"},
			{"SEQUENCE", "SEQUENZA"}, {"CONTINUOUS", "CONTINUA"}
		};
		return modes[index][settings_get().language == 1 ? 1 : 0];
	}
	if (group == 10 && index <= COLOR_PRESETS + 1) {
		return index ? tr(colors[index - 1]) : (settings_get().language == 1 ? "STANDARD" : "DEFAULT");
	}
	if (group == 9 && index < TALK_LEVELS) {
		static const char *talk[][2] = {{"NEVER", "MAI"}, {"5-15 MIN", "5-15 MIN"}, {"1-5 MIN", "1-5 MIN"}, {"20-60 S", "20-60 S"}};
		return talk[index][settings_get().language == 1 ? 1 : 0];
	}
	if (group == 7 && index < OBD_GAUGES) {
		static const char *gauges[][2] = {{"BAR", "BARRA"}, {"SHIFT LIGHT", "SHIFT LIGHT"}, {"DIAL", "QUADRANTE"}, {"NUMBER ONLY", "SOLO NUMERO"}};
		return gauges[index][settings_get().language == 1 ? 1 : 0];
	}
	if (group == 6 && index < OBD_SLOT_CHOICES) {
		static const char *slots[][2] = {	// At most 12 characters: they fill half a row in the list.
			{"HIDDEN", "NASCOSTO"}, {"COOLANT", "ACQUA"}, {"THROTTLE", "GAS"}, {"FUEL", "BENZINA"},
			{"BATTERY", "BATTERIA"}, {"INTAKE AIR", "ARIA ASPIR."}, {"ENGINE LOAD", "CARICO MOT."}, {"MANIFOLD KPA", "COLLETT. KPA"},
			{"TIMING ADV.", "ANTICIPO"}, {"SHORT TRIM", "CORR. BREVE"}, {"LONG TRIM", "CORR. LUNGA"},
			{"O2 SENSOR V", "LAMBDA V"}, {"ECU VOLTAGE", "TENSIONE ECU"}, {"MAF G/S", "MAF G/S"},
			{"OUTSIDE TEMP", "TEMP. FUORI"}, {"BARO KPA", "BAROM. KPA"}, {"RUN TIME", "TEMPO MOTORE"}
		};
		return slots[index][settings_get().language == 1 ? 1 : 0];
	}
	return "?";
}
