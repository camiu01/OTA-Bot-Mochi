/**
 * @file settings_help.h
 * @brief One plain sentence per setting, shown by holding a row and inside the slider.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <Arduino_GFX_Library.h>
#include <cstring>
#include "settings.h"
#include "../ui/i18n.h"
#include "../ui/text_layout.h"
#include "../ui/ui_theme.h"

namespace settings_help {
struct Entry { Text label; const char *en, *it; };
static const Entry entries[] = {
	{Text::EyesLabel, "Shape of the eyes. Tap for the next one.", "La forma degli occhi. Tocca per cambiarla."},
	{Text::ColorLabel, "Color of the eyes: pick one or mix your own.", "Il colore degli occhi: scegline uno o crealo tu."},
	{Text::MoodLabel, "The face shown when nothing else is going on.", "La faccia che tiene quando non succede nulla."},
	{Text::UiColorLabel, "Color of icons and buttons in the menus.", "Il colore di icone e pulsanti nei menu."},
	{Text::Standby, "Screen and sounds off until you touch it. It stays connected.", "Schermo e suoni spenti finche' non lo tocchi. Resta collegato."},
	{Text::QuickRow, "Chooses the tiles of the panel you pull down from the top of the eyes.", "Sceglie i riquadri del pannello che apri dal bordo alto degli occhi."},
	{Text::TextColor, "Color of the writing in the menus.", "Il colore delle scritte nei menu."},
	{Text::CardColor, "Color of the boxes and buttons behind the writing.", "Il colore di riquadri e pulsanti dietro le scritte."},
	{Text::DayLevel, "How bright the screen is in the day.", "Quanto e' luminoso lo schermo di giorno."},
	{Text::NightLevel, "How bright the screen is in night mode.", "Quanto e' luminoso lo schermo di notte."},
	{Text::IdleDim, "Lowers the light when nobody touches it for this long.", "Abbassa la luce se non lo tocchi per questo tempo."},
	{Text::NightAuto, "Turns night mode on and off at the hours below.", "Accende e spegne la notte agli orari qui sotto."},
	{Text::NightStart, "Hour when night mode turns on.", "Ora in cui inizia la notte."},
	{Text::NightEnd, "Hour when night mode turns off.", "Ora in cui finisce la notte."},
	{Text::NightManual, "Night mode right now, whatever the time is.", "Attiva subito la notte, a qualsiasi ora."},
	{Text::AlertSeconds, "How long a phone alert stays on screen.", "Per quanto un avviso resta sullo schermo."},
	{Text::HomeSeconds, "Untouched pages go back to the eyes after this time.", "Se non tocchi nulla, torna agli occhi dopo questo tempo."},
	{Text::Animation, "How lively the eyes move.", "Quanto si muovono gli occhi."},
	{Text::RandomMood, "Changes face by itself now and then.", "Ogni tanto cambia faccia da solo."},
	{Text::FaceFlow, "Return: one face, then back. Group: five in a row. Sequence: in order. Continuous: never stops.",
		"Ritorno: una faccia e torna. Gruppo: cinque di fila. Sequenza: in ordine. Continua: sempre."},
	{Text::FaceLibrary, "Choose which faces it may use.", "Scegli quali facce puo' usare."},
	{Text::Favorites, "Your starred faces, ready to pick.", "Le tue facce preferite, pronte da scegliere."},
	{Text::EditFavorites, "Add or remove a star from any face.", "Aggiungi o togli facce dalle preferite."},
	{Text::ImuMood, "Makes a face when you tilt, lift or bump it.", "Fa una faccia se lo inclini, alzi o urti."},
	{Text::Shake, "Shaking it makes it dizzy.", "Se lo scuoti, gli gira la testa."},
	{Text::CalibrateImu, "Teaches the motion sensor what still and level mean. Opens a guided page.", "Insegna al sensore com'e' fermo e dritto. Apre una pagina guidata."},
	{Text::AutoRotate, "Turns the picture when you turn the device. Off again after a restart.", "Gira l'immagine se giri il dispositivo. Al riavvio torna spento."},
	{Text::ScreenFlip, "Turns the picture upside down.", "Capovolge l'immagine."},
	{Text::Sound, "Turns every sound on or off.", "Accende o spegne tutti i suoni."},
	{Text::Level, "Loudness of voice and sounds. 0% is silent.", "Volume di voce e suoni. 0% e' muto."},
	{Text::Talk, "How often it speaks by itself. It always answers when you touch or move it.",
		"Quanto spesso parla da solo. Se lo tocchi o lo muovi risponde sempre."},
	{Text::TalkCar, "Also speaks by itself in car mode.", "Parla da solo anche in modo auto."},
	{Text::NightMute, "No sounds while night mode is on.", "Nessun suono durante la notte."},
	{Text::SoundSd, "Uses the voices and sounds on the microSD card.", "Usa le voci e i suoni sulla microSD."},
	{Text::SoundOptions, "Choose which events make a sound.", "Scegli quali eventi fanno suono."},
	{Text::TestSound, "Plays a short sound now.", "Fa subito un breve suono."},
	{Text::Faces, "Voice or sound when the face changes.", "Voce o suono quando cambia faccia."},
	{Text::TimerLabel, "Sound when a timer or a break ends.", "Suono a fine timer o pausa."},
	{Text::CallsAlerts, "Sound for phone calls and alerts.", "Suono per chiamate e avvisi."},
	{Text::Ambient, "Short chirps now and then, without words.", "Brevi versi ogni tanto, senza parole."},
	{Text::Charging, "Sound when you plug or unplug the cable.", "Suono quando attacchi o stacchi il cavo."},
	{Text::DashPage, "Choose what the Drive home shows: motion, engine, sensors or phone.", "Scegli cosa mostra il Cruscotto: movimento, motore, sensori o telefono."},
	{Text::RecordLabel, "Saves values once a second while Drive is on screen. ALL adds every sensor.", "Salva i valori ogni secondo con il Cruscotto aperto. TUTTO aggiunge ogni sensore."},
	{Text::ObdScan, "Looks for the car's Bluetooth OBD adapter on Drive pages.", "Cerca l'adattatore OBD Bluetooth nelle pagine Cruscotto."},
	{Text::ObdGauge, "How engine revs are drawn.", "Come vengono mostrati i giri motore."},
	{Text::ObdRpmMax, "Highest value on the rev gauge.", "Il massimo del contagiri."},
	{Text::ObdSlot1, "Engine reading in this box of the OBD page.", "Dato motore in questa casella della pagina OBD."},
	{Text::ObdSlot2, "Engine reading in this box of the OBD page.", "Dato motore in questa casella della pagina OBD."},
	{Text::ObdSlot3, "Engine reading in this box of the OBD page.", "Dato motore in questa casella della pagina OBD."},
	{Text::ObdSlot4, "Engine reading in this box of the OBD page.", "Dato motore in questa casella della pagina OBD."},
	{Text::LeanAxis, "Change it if the lean moves on the wrong side.", "Cambialo se la piega si muove nel verso sbagliato."},
	{Text::Language, "Language of the menus.", "La lingua dei menu."},
	{Text::Font, "Typeface of the menus.", "Il carattere dei menu."},
	{Text::Dashboard, "Calmer eyes; calls and phone data do not take over or light the screen.",
		"Occhi piu' calmi; chiamate e telefono non coprono ne' accendono lo schermo."},
	{Text::RouteDefault, "Large arrow, or all the details of the turn.", "Freccia grande, oppure tutti i dettagli della svolta."},
	{Text::PhoneMode, "Your phone type. Save: it restarts to apply.", "Il tuo telefono. Salva: si applica al riavvio."},
	{Text::FirmwareUpdate, "Update over Wi-Fi from a browser.", "Aggiorna via Wi-Fi dal browser."},
	{Text::WebSettings, "All these settings from a phone or computer.", "Tutte queste impostazioni da telefono o computer."},
	{Text::Diagnostics, "Battery, memory and connection details.", "Dettagli su batteria, memoria e collegamenti."},
	{Text::SdFirmware, "Update from a file on the microSD card.", "Aggiorna da un file sulla microSD."},
};
/** @brief Explanation of a row in the current language. @param label Translated label, compared by content. @return Sentence, or null. */
inline const char *find(const char *label) {
	for (const Entry &entry : entries) {
		if (std::strcmp(tr(entry.label), label) == 0) { return settings_get().language == 1 ? entry.it : entry.en; }
	}
	return nullptr;
}
/** @brief Centered wrapped sentence. @param gfx Canvas. @param sentence ASCII text, may be null. @param y Design top. @param most Line limit. @param color Ink. */
inline void paragraph(Arduino_GFX *gfx, const char *sentence, int16_t y, uint8_t most, uint16_t color = UI_MUTED) {
	const int16_t room = LCD_WIDTH - ui_s(48);	// What ui_center() can show without cutting a line.
	const uint8_t columns = uint8_t(room / (6 * ui_text_size(1)));
	const TextLines lines = wrap_text(sentence, columns > 34 ? 34 : columns, room);
	for (uint8_t i = 0; i < lines.count && i < most; ++i) { ui_center(gfx, lines.line[i], int16_t(y + i * 14), 1, color); }
}
}
