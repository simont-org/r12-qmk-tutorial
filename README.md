# Tutorial: configurare il tastierino R12 di Khor e compilarne il firmware
Come generare un proprio firmware per il tastierino **R12** di **Khor** installando l'ambiente **QMK** (Quantum Mechanical Keyboard) e configurando la tastiera a proprio piacimento.

 - Il repository principale di R12 si trova qui: https://github.com/MoltenKhor/R12
 - Il sito di QMK è questo: https://docs.qmk.fm/
 - La documentazione su **Helios** (micro basato su RP2040) comprensiva di pinout si trova qui:
   https://github.com/0xCB-dev/0xCB-Helios

# Passi da seguire per la configurazione
Questo tutorial presume che non si voglia seguire il percorso del forking del repository principale perché ad esempio:
 1. Non si dispone dell'ambiente di compilazione (es. mingw, ecc.) installato nel proprio PC
 2. Non si utilizza Github
 3. Non si conoscono le metodologie di compilazione e build, o non si sa cos'è un forking :-)

## Montaggio della tastiera

Seguire le istruzioni sulla pagina di Khor (https://github.com/MoltenKhor/R12) fino allo step 5.

E' inoltre possibile montare un encoder rotativo con switch di tipo EC11 

![encoder ec11](images/encoder_ec11.jpg)

ed utilizzarlo sia per la rotazione (es. rotella del mouse) sia come tredicesimo tasto. La posizione in cui va saldato è del tutto evidente.

![encoder 1](images/encoder1.jpg)

![encoder 2](images/encoder2.jpg)


## Installazione dell'ambiente QMK in Windows
Nella pagina Getting Started di QMK, https://docs.qmk.fm/newbs_getting_started, potete trovare il link a QMK MSYS: https://msys.qmk.fm/.

Il pulsante "latest version" porterà al download dell'installer per l'ultima versione.

Avviate l'installer facendo attenzione al fatto che l'ambiente completo occuperà quasi una decina di Gb, quindi assicuratevi di avere lo spazio necessario sul disco (io l'ho installato su un disco esterno).

Una volta completata l'installazione potete avviare l'ambiente e dare il comando

    qmk setup

che vi chiederà dove creare la root dei file per QMK (che di fatto è il famoso fork del repository QMK).
Vi ritroverete una cartella "qmk_firmware" che conterrà una directory "keyboards". Qui dentro potete creare una cartella col nome che vorrete dare al vostro firmware (es. R12-simont). Seguite le istruzioni più sotto (e i file di esempio in questo repository) per configurare il tastierino a piacere.

## Creazione del firmware
Una volta creati/modificati i file necessari per la configurazione, nell'ambiente QMK MSYS potete eseguire il comando:

    qmk compile -kb <keyboard> -km default
Dove \<keyboard> è il nome della vostra directory e \<default> è una delle versioni di keymap (ogni diversa keymap avrà una sua cartella che quindi dovrà essere specificata con questo parametro).

Se i file sono corretti, verrà generato nella root della cartella qmk_firmware un file dal nome

    <keyboard>_default.uf2
 che è pronto per essere caricato sulla R12.
 ## Caricamento del firmware
 Collegate la tastiera al PC e premete due volte di seguito il pulsantino di reset che si trova tra il micro e l'encoder (o lo spazio per l'encoder se non l'avete montato). Sul PC comparirà un nuovo disco che di fatto è la flash del micro (RP2040). Copiate il file .uf2 appena generato sulla directory radice del disco flash, il micro si resetterà e la vostra tastiera dovrebbe essere pronta per l'uso con la vostra configurazione.

 
# Configurazione della tastiera

Nella cartella keyboards trovate un esempio di configurazione con i file commentati per maggior chiarezza. In ogni caso il riferimento principale è il sito di QMK nella sezione Keymaps: https://docs.qmk.fm/keymap

In linea di massima il file da modificare è \<keymap.c>. Per creare questo file potete editare quello esistente, o generarlo con questo configuratore:

https://www.simont.org/r12/configurator.htm

che contiene una buona parte dei possibili descrittori di tasti (keycodes). La lista completa dei keycode è disponibile sul sito QMK alla pagina https://docs.qmk.fm/keycodes.

# Versione VIA + layer + display OLED

Con la versione "base" descritta sopra, ogni volta che si vuole cambiare anche un solo tasto bisogna modificare `keymap.c`, ricompilare e ricaricare il firmware.

Con **VIA** il firmware si compila **una volta sola**: la keymap viene salvata nella memoria della tastiera e si modifica dal browser con https://usevia.app. Le modifiche sono immediate, senza ricompilare né ricaricare niente.

Questa versione aggiunge anche:
 - **4 layer** (0-3), ognuno con tasti diversi e una diversa funzione per la rotazione dell'encoder
 - **cambio layer con l'encoder**: un tocco breve sul pulsante dell'encoder scrive `!`, tenendolo premuto per circa mezzo secondo si passa al layer successivo (0 → 1 → 2 → 3 → 0)
 - **display OLED** che mostra il layer attivo e i tasti correnti (vedi più sotto)

Tutti i file si trovano nella cartella [`VIA-OLED version`](VIA-OLED%20version):

| File | A cosa serve |
|---|---|
| `firmware/r12_simont_via.uf2` | Firmware già compilato, pronto da caricare (se non volete compilare) |
| `r12_simont_via.json` | Definizione della tastiera da caricare in usevia.app |
| `keyboards/r12_simont/` | Sorgenti da copiare in `qmk_firmware/keyboards/` per compilare |
| `anteprima-display.html` | Anteprima di cosa si vede sul display (apritela con un doppio clic) |

## Cosa cambia rispetto alla versione base

Se avete già la cartella `r12_simont` della versione base, le differenze sono poche:

1. **`keyboard.json`**: VID e PID diversi da `0xFEED` / `0x0000`. Sono i valori "segnaposto" di QMK e **VIA li rifiuta** (errore *"0xfeed is not a vendor id"*). Qui sono usati `0x5354` / `0x5212`; se ne scegliete altri, vanno cambiati **anche** nel file `r12_simont_via.json`.
2. **`config.h`**: righe per il display SH1106 (vedi la sezione sul display).
3. **Una nuova keymap `via`** in `keymaps/via/`:
   - `rules.mk` con `VIA_ENABLE = yes` e `ENCODER_MAP_ENABLE = yes`
   - `keymap.c` con i 4 layer, l'encoder e il codice del display
   - `font9.h`, il font usato dal display

La keymap `default` resta com'è: potete sempre tornare alla versione base.

## Compilazione

Copiate la cartella `VIA-OLED version/keyboards/r12_simont` dentro `qmk_firmware/keyboards/` (sovrascrivendo quella esistente) e nell'ambiente QMK MSYS date il comando:

    qmk compile -kb r12_simont -km via

Notate che la keymap ora è `via` e non `default`. Nella root di `qmk_firmware` verrà generato il file

    r12_simont_via.uf2

Se non volete compilare, potete usare direttamente quello in `VIA-OLED version/firmware/`.

## Caricamento

Come per la versione base: doppio clic sul pulsantino di reset, compare il disco `RPI-RP2`, copiateci il file `.uf2`.

In alternativa: scollegate il cavo, **tenete premuto il tasto in alto a sinistra** e ricollegate il cavo (Bootmagic). Attenzione: in questo modo si cancella anche la configurazione VIA salvata nella tastiera.

## Configurazione con usevia.app

Serve **Chrome** o **Edge** (Firefox e Safari non supportano WebHID, il sistema che VIA usa per parlare con la tastiera).

**La prima volta:**
1. Aprite https://usevia.app
2. Andate su **Settings** (icona ingranaggio) e attivate **Show Design tab**
3. Nella scheda **Design** cliccate **Load** e scegliete il file `r12_simont_via.json`.
   Serve perché la R12 non è nel database ufficiale di VIA. La definizione resta salvata nel browser: se cambiate browser o PC va ricaricata.
4. Tornate su **Configure** e cliccate **Authorize device**, scegliendo `r12_simont`

**Uso:**
 - In alto vedete i numeri **0 1 2 3**: sono i layer. Selezionate un layer, cliccate un tasto e poi scegliete il nuovo keycode nella parte bassa della pagina. La modifica è subito attiva e salvata nella tastiera.
 - **Trasparente** (`▽`, sezione *Special*): il tasto si comporta come quello del layer 0. Nei layer 1-3 tutti i tasti partono trasparenti.
 - **Encoder**: cliccando sulla manopola si assegnano la rotazione oraria e antioraria, diverse per ogni layer.
 - **Pulsante dell'encoder**: deve restare **`!/L+`** (sezione *Custom* → *Knob !/L+*) su tutti e 4 i layer, altrimenti non si cambia più layer. Se volete un altro modo di cambiare layer, nella sezione *Layers* ci sono:
   - `TO(n)`: va al layer n e ci resta
   - `MO(n)`: attiva il layer n solo finché tenete premuto il tasto
   - `TG(n)`: accende/spegne il layer n
 - **Backup**: nella scheda **Save + Load** potete salvare la configurazione in un file e ricaricarla in seguito. Fatelo prima di caricare un nuovo firmware.

## Problemi noti

 - **Dopo aver caricato un nuovo firmware i layer non cambiano più**: il firmware non sempre azzera la configurazione salvata nella tastiera, e il pulsante dell'encoder può restare `!` invece di `!/L+`. Riassegnate *Custom → Knob !/L+* in tutti e 4 i layer.
 - **"VIA could not find a V3 definition"**: non è un errore. Significa solo che va caricato il file JSON nella scheda *Design*.
 - **"0xfeed is not a vendor id"**: il firmware ha ancora VID `0xFEED`. Compilate la versione VIA (vedi sopra).
 - **Cambiate layer ma i tasti sono uguali**: i layer 1-3 sono trasparenti finché non ci assegnate qualcosa.

## Display OLED

Il firmware è predisposto per un display **1,3" 128x64 I2C con chip SH1106**, il classico modulo a 4 pin. Funziona anche **senza display collegato**: all'avvio il firmware lo cerca e, se non risponde, lo ignora.

**Collegamento:**

| Pin display | Pin Helios |
|---|---|
| GND | GND |
| VCC | 3V3 |
| SCL | GP3 |
| SDA | GP2 |

Attenzione: su alcuni moduli l'ordine dei pin è VCC-GND invece di GND-VCC. Controllate la serigrafia prima di saldare, perché invertire l'alimentazione brucia il display.

Se avete un display **0,96" con chip SSD1306**, cancellate da `config.h` le righe `OLED_IC` e `OLED_COLUMN_OFFSET` e ricompilate.

**Cosa si vede:** in alto il layer attivo (in negativo), sotto una tabella con i tasti del layer corrente, come in VIA. A destra c'è l'encoder: in alto il pulsante, sotto la rotazione antioraria (◄) e oraria (►). Un piccolo angolino in alto a sinistra di una cella indica un tasto trasparente, che quindi mostra il tasto del layer 0. I tasti vengono letti dalla memoria VIA: se cambiate un tasto in VIA, il display si aggiorna da solo.

Layer 0:

![display layer 0](images/oled_layer0.png)

Layer 1 (con `A` e `B` assegnati, il resto trasparente):

![display layer 1](images/oled_layer1.png)

Il display si spegne dopo 60 secondi di inattività per non rovinarsi, e si riaccende al primo tasto premuto.

Le etichette dei tasti sono al massimo di 3 caratteri (`ESC`, `ENT`, `F12`, `TO2`...). Il font è disegnato apposta, alto 9 pixel: lo trovate in `font9.h`.

# Todo

 - Provare il display sull'hardware (codice pronto, verificato solo in simulazione)
 - Disegnare un case da stampare in 3d
