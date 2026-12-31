# DISTRAX 03

Plugin audio **VST3 a 64 bit** per Windows, prodotto da **Lorenzo Innocente**.  
È pensato per **Universal Audio LUNA** e si inserisce sulle stem separate dall’AI (Bass, Other, Voice, Drums), tipiche di registrazioni fatte con action camera come la DJI Action 4.

DISTRAX 03 ripristina frequenze mancanti, intelligibilità, transienti e fase, e riduce bleed, artefatti metallici/acquosi, code di riverbero sporche e cancellazioni di fase. Il DSP è a **latenza zero** e pensato per restare leggero anche con 4–6 istanze aperte insieme.

## Scaricare il plugin da GitHub Actions

1. Apri la repository su GitHub e vai alla scheda **Actions**.
2. Apri l’ultimo workflow **Build DISTRAX 03 VST3** andato a buon fine (pallino verde).
3. In fondo alla pagina, nella sezione **Artifacts**, scarica **DISTRAX-03-Windows-VST3**.
4. Estrai lo zip: dentro trovi la cartella `DISTRAX 03.vst3`.

Puoi anche avviare il workflow a mano da **Actions → Build DISTRAX 03 VST3 → Run workflow**.

## Installazione in LUNA (Windows)

1. Chiudi Universal Audio LUNA.
2. Copia la cartella `DISTRAX 03.vst3` in:

   `C:\Program Files\Common Files\VST3`

   Windows può chiedere i permessi di amministratore: confermali.
3. Riapri LUNA.
4. Vai nel **Plug-In Manager** di LUNA e avvia una nuova scansione dei plugin.
5. Cerca **DISTRAX 03** (produttore: Lorenzo Innocente) e inseriscilo come insert sulla traccia della stem.

Il plugin accetta stem **mono e stereo**. Il selettore **AUTO / MONO / STEREO** è nel pannello Advanced; in AUTO riconosce da solo se la stem è mono.

## Uso rapido

1. Scegli il profilo della stem: **VOICE, PIANO, DRUMS, GUITAR, BASS, KEYBOARDS, HAMMOND, OTHER**.
2. Premi **ANALYZE** e lascia suonare circa 2,5 secondi: il plugin imposta trim, de-noise, de-reverb, transienti ed enhancer. Poi puoi ritoccare ogni controllo.
3. Scegli **PURE** (restauro trasparente) oppure **HEAT** (calore console/valvolare, saturazione ispirata al Distressor).
4. Usa **DE-ESS** sulle voci o sulle alte frequenze aspre.
5. I pulsanti **LISTEN** fanno ascoltare solo il contributo (o il delta) dello stage.
6. **ADVANCED** mostra mix per stadio, drive, HPF, release, low-end, mono-maker e correzione di fase.

I preset utente si salvano in:

`%APPDATA%\Lorenzo Innocente\DISTRAX 03\Presets`

## Compilazione da sorgente

Requisiti: CMake 3.22+, compilatore C++17. JUCE 8 viene scaricato automaticamente (`FetchContent`, tag `8.0.18-security`).

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Su Windows il bundle VST3 viene generato in:

`build/Distrax03_artefacts/Release/VST3/DISTRAX 03.vst3`

I test DSP:

```bash
./build/DistraxTests
```

(su Windows: `build\Release\DistraxTests.exe`)

## Licenza d’uso

Uso personale. JUCE 8 è soggetto alla licenza JUCE: per un uso personale va rispettata la licenza scelta sul sito juce.com.
