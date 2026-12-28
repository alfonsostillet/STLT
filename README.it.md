<img src="docs/images/stlt-logo.png" alt="STLT" width="128">

# STLT

**STLT è un software per VJ e installazioni visive multimediali.** È gratuito e open source, ed è fatto di due parti fondamentali, a un clic l'una dall'altra:

- **La Grid**, per suonare dal vivo: un software da VJ classico, con layer su cui lanciare i file sul momento e con velocità.
- **La Timeline**, per costruire uno show in anticipo: tracce video e audio, blocchi e cue, da mandare poi in diretta perfettamente a tempo con i musicisti, gli attori, i registi o lo spettacolo.

Si passa dall'una all'altra con le due icone in alto a destra (o col tasto Tab). Ognuna tiene la sua disposizione dei pannelli e la sua configurazione delle uscite, e tutte e due usano le stesse clip e gli stessi effetti.

> 🇬🇧 **[Read this page in English](README.md)**

**[Scarica STLT](https://github.com/alfonsostillet/STLT/releases/latest)** per Windows, macOS (Apple Silicon) o Linux.

> **Cercasi utenti Mac.** La versione per macOS viene compilata in automatico ma **non è mai stata provata su un Mac vero**. Se puoi provarla, ogni riscontro è molto gradito, anche solo "si apre" o "non si apre": [apri una segnalazione](https://github.com/alfonsostillet/STLT/issues).

## Le novità della 2.0.8

- **Ogni pulsante del pannello STLT-CHASER si mappa da solo**, in MIDI o da tastiera: Chaser e All su due pad diversi, e così Scaling, Animate con la sua durata e gli Off/On dei gruppi. Sul controller resta acceso quello scelto.
- **Scaling sta in cima, sopra Driver**, nello stesso posto con Chaser e con All.

## Le novità della 2.0.7

- **I video spostati vengono ritrovati**: un disco esterno che torna come F: invece di D:, un disco rinominato, una cartella copiata altrove. STLT li cerca da solo all'apertura; quelli che restano introvabili sono nella finestra *Missing Files* (*Composition → Find Missing Files…*), dove si indica un file o una cartella in cui cercare.

## Le novità della 2.0.6

- **L'importazione parte dal Layer 1, Colonna 1** e usa i layer che ci sono: una griglia 8 × 8 su 8 layer non ne aggiunge. Le celle con una clip vengono saltate; se manca spazio, la griglia prende più colonne.
- **Un video entra una volta sola nello stesso deck**, e STLT dice quando lo lascia fuori. Su un altro deck si può mettere.
- **Il frame rate in alto a destra** è quello della composizione (col mouse sopra, anche quello dell'interfaccia).

## Le novità della 2.0.5

- **Mac: non si chiude più.** STLT si chiudeva sul Mac appena un pannello, un menu o un suggerimento usciva dalla finestra principale. Ora ogni finestra usa la stessa versione di OpenGL.
- **STLT-CHASER in un pannello tutto suo** (*Open Panel* nel deck): un piccolo rotary per la sequenza, che cambia subito, sul beat o sulla barra come le clip; i pulsanti delle sequenze da mappare in MIDI o da tastiera; Driver Chaser/All; lo Step animato a beat o a secondi; i gruppi che si accendono con un pulsante.
- **Ctrl+T, l'uscita di sicurezza**: chiude l'editor dell'Advanced Output, porta l'uscita in una finestra e ridà il mouse all'interfaccia. Chiuso l'Advanced Output, i menu rispondono subito.
- **Più di 10 file insieme**: una finestra chiede come metterli nel deck (un layer, più layer o una griglia righe × colonne), saltando le celle occupate.
- **Advanced Output → Map → + Grid**: tante slice in un colpo, a griglia, in fila o a raggiera con anelli, nello spazio libero più grande della composizione e dello schermo.
- **Il frame rate della composizione**: Auto o 24, 25, 30, 50, 60 fps; l'interfaccia resta fluida e NDI annuncia il frame rate vero.
- **L'Advanced Output** ha una cornice e un titolo arancio; **NIMS PRO LINK per Windows** ha icona, versione e manifest.

## Le novità della 2.0.4

- **I progetti si aprono subito**: il deck compare all'istante e le clip arrivano una alla volta ("Loading..." nelle celle ancora in arrivo), aperte in parallelo in sottofondo mentre il programma continua a funzionare. Prima tutto il programma restava fermo finché non si aprivano tutte le clip di tutti i deck. Le clip che suonavano ripartono appena caricate, e una clip lanciata mentre si carica parte appena è pronta.
- **Un avvio più veloce**: STLT non carica più tutti i plugin installati per Resolume (*Extra Effects*), che potevano richiedere molti secondi. I nostri effetti, STLT-CHASER compreso, arrivano con STLT; per usare anche i plugin di Resolume, aggiungi la loro cartella dal pannello Effects (*Plugin Folders*).
- **Un installer per Windows** (`STLT-…-windows-setup.exe`): menu Start, doppio clic su un `.stltvj` per aprirlo in STLT, disinstallazione da *Impostazioni → App*. Lo zip c'è sempre.
- **Move Clips segue le clip**: spostando le clip scelte con le frecce il deck scorre fino a loro, e trascinandole verso il bordo sinistro o destro del deck scorre da solo, così una clip va dalla colonna 30 alla colonna 1 in un solo trascinamento.
- **NIMS Links**: il pannello Track Links ora si chiama NIMS Links, così si capisce che è di NIMS PRO LINK.
- **Suggerimenti del mouse**: l'aiuto che compare vicino al mouse si può spegnere, con il pulsante **TIPS** accanto a Clips to (anche nel menu View e in Preferenze > Generali). Acceso di serie.

## Le novità della 2.0.3

- **I preset di Resolume**: un Advanced Output con un preset caricato in Resolume si importa di nuovo (*Import Resolume*), e lo segue anche STLT-CHASER 1.3.1 incluso. Con un preset caricato, Resolume scrive in `AdvancedOutput.xml` solo il nome del preset; ora STLT legge l'impostazione dal file del preset. Grazie a [fx1114](https://github.com/fx1114) per la segnalazione.

## Le novità della 2.0.2

- **L'interruttore NIMS**: un pulsante **NIMS** accanto a LINK accende e spegne NIMS PRO LINK, come Ableton Link. Un layer non resta più bloccato mentre suona una traccia collegata: se ci lanci o fermi a mano una clip, NIMS si spegne da solo; premi di nuovo NIMS e ogni clip collegata torna al punto della sua traccia.
- **NIMS Links**: un pannello con tutte le tracce passate sui deck del DJ, ricordate da una serata all'altra, e la loro clip. Colleghi una clip a una traccia senza che il DJ la suoni; la X scollega. Una clip per traccia.
- **Nascondere i fader Master e Audio di un layer** (*Preferences → General*), per gli show senza audio o dove si usa solo l'opacità. Grazie a [l3lab](https://github.com/l3lab) per l'idea e il codice.

## Le novità della 2.0.1

- **NIMS PRO LINK** (anteprima): il Traktor del DJ guida le tue clip da un altro computer. Quando il DJ fa partire una traccia, la sua clip parte nel suo layer e la segue; il tempo segue il deck in onda, e gli stem di Traktor possono muovere qualsiasi parametro. [Come si usa](#nims-pro-link-traktor-guida-le-tue-clip-anteprima).
- **Un crash corretto**: una clip con l'audio poteva far chiudere STLT dopo un salto (un cue, un loop, un rilancio), a caso e soprattutto su Windows.

## Le novità della 2.0

- **Una nuova interfaccia**, scura e calda (il look *Ember*), con il deck disegnato a blocchi e tutta l'interfaccia che si può ingrandire.
- **L'Advanced Output in tre passi**: *Screens* (da dove esce l'immagine), *Map* (quale parte dell'immagine va dove) e **Stage**, una vista 3D del luogo in metri con i proiettori dove staranno davvero.
- **Un menu Output più completo**: schermo intero o finestra su ogni display, condivisione della composizione via NDI e Spout/Syphon, identificazione dei display, una test card e un'istantanea in PNG.
- **Mappature che seguono la selezione**: un tasto o un controllo MIDI può agire su un layer o una clip fissi, oppure sul layer o sulla clip selezionati.
- **STLT-CHASER** con lo stesso look e un selettore degli schermi: tutti affiancati, uno solo, oppure la composizione.

## La Grid: suonare dal vivo

![La Grid: i layer a sinistra, le clip in colonne a destra, sotto il multiview di quattro schermi e i pannelli di composizione, clip ed effetti](docs/images/stlt-grid.webp)

- **Layer, colonne e deck**: lanci una clip, una colonna intera oppure la clip precedente e successiva. I deck sono pagine di clip sugli stessi layer, e cambiare deck non ferma mai quello che sta suonando.
- **Crossfader A/B** e, su ogni layer, blend mode, fader separati per master, audio e video, velocità, bypass e solo.
- **Il tuo spazio di lavoro**: ogni pannello si sposta, si aggancia, si mette a schede, si divide o diventa una finestra su un altro monitor. Le disposizioni si salvano con un nome.
- **Zoom di tutta l'interfaccia**: *View → Zoom In / Zoom Out* (Ctrl + e Ctrl −, Ctrl 0 per il 100 %) ingrandisce o rimpicciolisce tutto, così si legge bene sia su un portatile da 13" sia su un monitor da 27".
- **Controllo su tutto**: catene di effetti sulla composizione, su un layer o su una singola clip, ognuno con il suo mix.
- **Una moltitudine di effetti**: effetti e sorgenti integrati, circa 200 shader ISF e plugin FFGL 2.
- **Qualsiasi parametro si anima**: a tempo di BPM, su una durata in secondi o seguendo il suono in ingresso (livello, bassi, medi, alti).
- **Monitor multiview**: la composizione, tutti gli schermi affiancati, un solo schermo o un solo layer. Un Preview Monitor a parte fa vedere una clip prima di mandarla in uscita.
- **Clip**: punti di in e out, 8 cue point, BPM Sync, trigger Normal, Toggle e Piano, transizioni, lancio al prossimo beat o alla prossima battuta, audio a tempo con l'immagine.
- **Mappatura da tastiera, MIDI e OSC**, con preset da salvare e portare su un altro computer. Ogni mappatura agisce **per posizione** (sempre il layer 2, sempre quella clip) o **sulla selezione** (il layer selezionato, la clip selezionata), così otto fader di un controller comandano il layer che stai guardando. I pad mappati si illuminano sul controller, a colori sull'Akai APC mini mk2.

## L'Advanced Output: dall'immagine al luogo

L'**Advanced Output** porta il video su qualsiasi palco, in tre passi. Una striscia sotto i passi mostra sempre tutto il percorso: l'immagine, le slice in cui è tagliata, gli schermi che compongono e dove va ogni schermo.

### 1. Screens: da dove esce l'immagine

![Passo 1, Screens: quattro uscite come schede (un processore LED, due proiettori e uno stream), sotto i display di questo computer, a destra le impostazioni dello schermo selezionato](docs/images/stlt-output-screens.webp)

Ogni schermo è un'immagine che STLT manda fuori: trascinalo su uno dei tuoi display, dagli una finestra, oppure mandalo in rete via **NDI** e ad altri programmi con **Spout** (Windows) o **Syphon** (macOS). STLT chiede prima di coprire il proprio display.

### 2. Map: quale parte va dove

![Passo 2, Map: le slice elencate a sinistra, la composizione da cui prendono e lo schermo del processore LED su cui vanno affiancati, a destra le impostazioni della slice selezionata](docs/images/stlt-output-map.webp)

Cosa **prende** una slice dalla composizione e dove **va** sul suo schermo, affiancati, con lo stesso colore e lo stesso numero. Slice e poligoni di qualsiasi forma, warp prospettico, a griglia, a griglia curva e a contorno Bézier, maschere, soft edge per fondere i proiettori, test pattern e preset. STLT segnala i problemi che trova (uno schermo che non va da nessuna parte, due slice sovrapposte su un LED) e importa anche l'`AdvancedOutput.xml` di Resolume.

### 3. Stage: il luogo, in 3D

![Passo 3, Stage: una facciata, il terreno e un palco in 3D, due proiettori che illuminano la facciata con i loro pixel per metro e lux, la zona in cui si sovrappongono contornata, a destra le impostazioni del proiettore selezionato](docs/images/stlt-output-stage.webp)

Progetta una proiezione prima di arrivare sul posto. Inserisci le superfici nella loro misura reale in metri (una facciata, pareti, un pavimento, blocchi), poi i proiettori dove staranno, con i dati della loro scheda tecnica: ottica, escursione dello zoom, lens shift, lumen. STLT mostra cosa illumina ogni proiettore, quanto è nitido (**pixel per metro**) e quanto è luminoso (**lux**) lì, dove due proiettori si sovrappongono e quanta parte dell'immagine finisce nel vuoto. Guarda **attraverso** l'ottica di un proiettore, poi **crea le slice da lì**: ogni superficie che illumina diventa una slice già in prospettiva, da rifinire sul posto.

La Grid e la Timeline hanno ognuna **la sua configurazione**, così gli schermi di uno show non toccano la tua mappatura dal vivo; una si può copiare nell'altra.

### STLT-CHASER incluso

![L'editor di STLT-CHASER aperto sul processore LED di STLT: 24 slice, quelle centrali accese da un chase dal centro verso l'esterno fatto con la Factory a sinistra, il sequencer di step in basso](docs/images/stlt-chaser.webp)

Bump, chase, tendine, ritardi e contorni sulle tue slice. *Output → Chaser...* apre l'editor sulle slice dell'Advanced Output, schermo per schermo o tutti insieme, e gli effetti STLT-CHASER, STLT-WIPER e STLT-OUTLINER sono nel pannello Effects. Ogni sequenza è un pulsante che puoi mappare su un pad MIDI o un tasto, per cambiare sequenza dal vivo.

È costruito intorno a **[STLT-CHASER](https://github.com/alfonsostillet/stlt-chaser)**, il nostro plugin gratuito per Resolume, e funziona allo stesso modo. **Per le istruzioni fai riferimento alla guida del plugin per Resolume**: [italiano](https://github.com/alfonsostillet/stlt-chaser/blob/main/docs/GUIDA.md), [English](https://github.com/alfonsostillet/stlt-chaser#readme).

## La Timeline: costruire uno show

![La Timeline: due blocchi (Song 1, Song 2) sopra due tracce video di clip, sotto le clip del deck e il multiview di quattro schermi](docs/images/stlt-timeline.webp)

Qui crei uno show da zero e poi lo mandi in diretta, agganciato a chi guida lo spettacolo.

- **Tracce video e audio**, come in un programma di montaggio: trascini le clip dalla Grid, da Files o dal desktop, poi le sposti, le copi, le accorci e le tagli. Le tracce si rinominano e si riordinano, ognuna con mute e solo.
- **Keyframe** su opacità, posizione, scala, rotazione e volume, effetti su ogni clip e una linea del volume sulle tracce audio.
- **Tracce sugli schermi**: ogni traccia video va su tutti gli schermi o su uno solo, per esempio lo schermo centrale su una traccia e quelli laterali su altre.

### I blocchi

La **traccia dei blocchi** divide lo show nei suoi pezzi, di solito le canzoni. Ogni blocco dice cosa succede quando finisce:

| Alla fine del blocco | Cosa succede |
| --- | --- |
| **Next** | prosegue con quello che viene dopo |
| **Loop** | ricomincia da capo, finché non decidi di cambiare blocco |
| **Hold** | si ferma sull'ultimo fotogramma |
| **Black** | si ferma e l'uscita va a nero |

Così è lo show ad aspettare chi è sul palco, e non il contrario. Ogni blocco è un **cue**: ci vai col suo pulsante o con le frecce, oppure lo mappi su un tasto, un controllo MIDI o un messaggio OSC.

### A tempo con tutto

- **Timecode**: la timeline segue **LTC**, **MTC** e **Art-Net**, parte, si ferma e salta con lui, da un banco audio, un DAW o una console luci.
- **Tempo**: **Ableton Link** e **MIDI clock**, con un ritardo regolabile per i proiettori e i LED che mostrano l'immagine in ritardo. I CDJ Pioneer si agganciano attraverso PRO DJ LINK Bridge di Pioneer.

## NIMS PRO LINK: Traktor guida le tue clip (anteprima)

![STLT con il pannello Traktor a destra: i quattro deck del DJ con tracce, stem e fader; nella griglia le clip collegate alle tracce portano la lettera del loro deck, e la clip di Kerala suona nel layer 2](docs/images/stlt-nimslink.webp)

Come Pro DJ Link di Pioneer e StageLinQ di Denon, ma per **Traktor**: i deck del DJ arrivano via rete a STLT, sul computer del VJ.

- **Il visual segue la traccia.** Quando il DJ fa partire una traccia, la clip collegata parte nel suo layer, nel punto in cui è la traccia. Segue pausa, cue, hotcue, loop e pitch.
- **Il mix del DJ è il mix dei visual.** L'opacità di una clip collegata segue il fader del canale della sua traccia. Finché il DJ ascolta una traccia solo in cuffia (fader giù), il suo visual aspetta.
- **Tempo.** BPM e beat di STLT seguono il deck in onda (in play, con il fader più alto), con le battute sulla griglia di Traktor.
- **Gli stem su qualsiasi parametro.** Nel menu *Animate* di qualsiasi parametro scegli *Traktor Drums*, *Bass*, *Other*, *Vocals* o *Level*.
- **L'interruttore NIMS.** Il pulsante **NIMS** nella barra in alto, accanto a LINK, lo accende e lo spegne come Ableton Link: acceso, le clip collegate seguono il DJ; spento, i layer sono tuoi. Se lanci o fermi a mano una clip su un layer che NIMS sta suonando, NIMS si spegne da solo, così non resti mai bloccato; premi di nuovo NIMS e ogni clip collegata torna al punto della sua traccia. Si può mappare su un tasto o un pad MIDI.
- **NIMS Links.** Il pannello **NIMS Links** elenca tutte le tracce passate sui deck del DJ, ricordate da una serata all'altra, con la loro clip. Trascina una traccia su una clip per collegarla senza che il DJ la suoni; la **X** scollega (anche su ogni deck del pannello Traktor). Una traccia ha una sola clip: collegarla a un'altra clip sostituisce il collegamento vecchio.

<img src="docs/images/nimslink-transmitter.webp" alt="Il trasmettitore NIMS PRO LINK: le spie di Traktor, della rete e dei VJ collegati, poi i quattro deck, con Kerala in play e il suo visual in onda" width="440" align="right">

**Come si usa**

1. **Il computer del DJ.** Scarica il trasmettitore dall'[ultima release](https://github.com/alfonsostillet/STLT/releases/latest): `NIMSProLink` per Windows o per macOS. Aprilo e premi **Set up Traktor**; chiede la password di amministratore.
2. **Traktor.** In *Preferences → Controller Manager* scegli *Add… → Native Instruments → Kontrol D2*, poi riavvia Traktor. Non serve un D2 vero. La spia TRAKTOR del trasmettitore diventa verde.
3. **La rete.** Collega i due computer con un cavo Ethernet (meglio), oppure mettili sulla stessa rete.
4. **STLT.** Apri il pannello **Traktor** (*View → Traktor*): i deck del DJ compaiono da soli. La prima volta Windows chiede se STLT può usare la rete: consentilo.
5. **Collega le clip.** Trascina un deck su una clip della griglia, oppure tasto destro su una clip e scegli una traccia. La clip prende la lettera del deck. Il collegamento resta salvato nella composizione, per titolo, artista e durata: funziona su qualsiasi deck e anche la sera dopo.

Da lì in poi non c'è niente da fare: il DJ suona, i visual seguono. Il trasmettitore mostra al DJ quali tracce hanno un visual e quale è in onda.

- **Senza Traktor.** Per provare prima la rete, avvia il trasmettitore con `--demo`: manda quattro deck finti.
- **Se STLT non trova il DJ.** Sulle reti che bloccano i broadcast, scrivi l'indirizzo del computer del DJ in *Preferences → Sync → NIMS PRO LINK → Addresses*.
- **Se l'immagine arriva in ritardo.** *Preferences → Sync → Latency* imposta il ritardo del proiettore o del LED. *Offset*, nel pannello Clip, sposta una sola clip rispetto alla sua traccia.

Il trasmettitore aggiunge un piccolo script suo alla mappatura del Kontrol D2. Traktor in sé non viene modificato, e **Remove from Traktor** nel trasmettitore rimette tutto com'era. Altri dettagli in **[docs/NIMSLINK.md](docs/NIMSLINK.md)** (in inglese).

> **Anteprima.** NIMS PRO LINK è stato provato con deck simulati (le prove misurano circa 1-2 ms di errore sulla posizione della traccia), non ancora con Traktor su due computer veri. Ogni riscontro è gradito: [apri una segnalazione](https://github.com/alfonsostillet/STLT/issues).

## E poi

- **Riproduzione veloce**: HAP e DXV 3 vanno direttamente alla scheda video, con salti istantanei a qualsiasi frame. Suonano anche H.264, HEVC, ProRes, DNxHD, VP9, PNG, JPEG, GIF e altri, con la decodifica hardware dove c'è; il pannello Clip indica il codec e suggerisce HAP o DXV quando una clip pesa sul processore.
- **Il menu Output**: tutta la composizione a schermo intero o in una finestra su qualsiasi display, condivisa via NDI o Spout/Syphon, un numero su ogni display per riconoscerli, una test card e un'istantanea in PNG.
- **Movimento regolare**: l'orologio dei fotogrammi si aggancia all'aggiornamento del display, e il pannello Performance mostra i tempi di ogni layer.
- **Annulla e ripeti** per tutto, anche per l'intero Advanced Output.

Tutto il resto, dalle scorciatoie agli indirizzi OSC fino alla conversione delle clip in HAP, è nella **[guida completa](app/README.md)** (in inglese).

## Installazione

Scarica il file per il tuo sistema dall'**[ultima release](https://github.com/alfonsostillet/STLT/releases/latest)**. I programmi non sono firmati, quindi la prima volta il sistema può avvisarti.

- **Windows**: avvia `STLT-…-windows-setup.exe`. Installa STLT solo per te senza chiedere un amministratore (o per tutti, se scegli così), lo mette nel menu Start, apre le composizioni `.stltvj` con un doppio clic e si toglie da *Impostazioni → App*. Se Windows ti avvisa, scegli *Ulteriori informazioni → Esegui comunque*. Preferisci senza installer? `STLT-…-windows.zip` è lo stesso programma: estrai tutta la cartella e avvia `STLT.exe`.
- **macOS** (Apple Silicon, per ora non provato): estrai e sposta `STLT.app` dove vuoi. La prima volta aprila col tasto destro → *Apri*, oppure da *Impostazioni di Sistema → Privacy e sicurezza → Apri comunque*.
- **Linux** (compilato su Ubuntu 24.04): estrai e avvia `stlt`. Usa le librerie FFmpeg, GLEW e GTK 3 del sistema.
- **Trasmettitore NIMS PRO LINK**, per il computer del DJ (Windows o macOS): `NIMSProLink-…-windows.zip` contiene `NIMSProLink.exe`, e `NIMSProLink-…-macos.zip` contiene `NIMS PRO LINK.app`.

## Compilare

CMake 3.20+ e un compilatore C++17; i pacchetti per ogni sistema sono in [app/README.md](app/README.md#building). Clona con `--recursive` per avere anche STLT-CHASER.

```bash
cmake -S app -B app/build -DCMAKE_BUILD_TYPE=Release
cmake --build app/build --config Release --parallel
```

Ogni push compila le versioni per Windows, macOS e Linux ed esegue i test (GitHub Actions, *STLT app*); le build sono allegate a ogni esecuzione.

## Sostieni il progetto

STLT è gratuito. Se il progetto ti è piaciuto e vuoi sostenermi per i progetti futuri, se puoi, puoi [offrirmi un caffè](https://buymeacoffee.com/sud_stillet) ☕

<a href="https://buymeacoffee.com/sud_stillet"><img src="https://cdn.buymeacoffee.com/buttons/v2/default-yellow.png" alt="Buy Me a Coffee" width="180"></a>

## Riconoscimenti e licenza

Questo progetto è stato creato anche grazie all'utilizzo di [Claude](https://claude.ai), l'AI di Anthropic.

STLT è un progetto indipendente. Non è affiliato a Resolume, a Native Instruments né ai produttori di altri prodotti, né approvato da loro. Traktor è un marchio di Native Instruments.

GPL-3.0: vedi [LICENSE](LICENSE) e [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Su questa versione

Questa è la versione 2.0.8: la 2.0 con STLT-CHASER in un pannello tutto suo, tante slice in un colpo, il frame rate della composizione, la versione per Mac che non si chiude più, i progetti che si aprono subito, un avvio più veloce, un installer per Windows, un crash corretto, i preset dell'Advanced Output di Resolume importati, NIMS PRO LINK in anteprima con l'interruttore NIMS e NIMS Links, e i fader di un layer a scelta. La 2.0 ha portato una nuova interfaccia e un Advanced Output ricostruito intorno al luogo su cui proietti. Avrà sicuramente ancora dei bug. Non sono riuscito a provare la versione per Mac; so per certo che quella per Windows funziona. Se qualcuno volesse mandarmi un feedback ne sarei contento: [apri una segnalazione](https://github.com/alfonsostillet/STLT/issues). L'interfaccia della 1.x resta sul branch [`classic-ui`](https://github.com/alfonsostillet/STLT/tree/classic-ui).
