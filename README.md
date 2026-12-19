# BM60EC Rev1 — QMK VIA v13 + Persistent Per-Key RGB

Firmware QMK customizado para o **KPRepublic BM60HSRGB_EC Rev1 (`0x4B50:0xEF9C`)** com:

- **VIA v13** + **Encoder Map nativo** (`ENCODER_MAP_ENABLE = yes`)
- **4 camadas** pré-configuradas com o layout atual
- **RGB Matrix enxuto** (apenas **Solid Color** + **Per-Key Custom RGB** — `MOUSEKEY_ENABLE = no` e animações extras removidas para caber com folga nos 28 KB de flash do ATmega32U4)
- **Cor e liga/desliga individual persistidos em EEPROM** para todos os **69 LEDs** (63 teclas + 6 LEDs de underglow)
- **Definição VIA v3** (`bm60ec-rev1-perkey-via.json`) validada com o parser do OpenMouse

## Como gravar o firmware (QMK Toolbox)

1. Baixe `kprepublic_bm60hsrgb_ec_rev1_via_perkey.hex` (ou o artifact do GitHub Actions).
2. Abra o **QMK Toolbox**.
3. Coloque o BM60EC em modo DFU por uma das 3 formas:
   - Pressione `Fn + LCtrl` (`QK_BOOT`), **ou**
   - Segure `Esc` enquanto pluga o cabo USB (*Bootmagic*), **ou**
   - Aperte o botão físico de reset atrás da PCB.
4. No QMK Toolbox, confira que apareceu **Atmel DFU device connected**, selecione o arquivo `.hex`, mantenha **ATmega32U4** em MCU e clique em **Flash**.

## Como configurar no OpenMouse

1. Acesse [control.openmouse.app](https://control.openmouse.app/) e conecte o BM60EC.
2. Abra a aba **Advanced** → **Custom VIA definition** → **Load** e selecione `bm60ec-rev1-perkey-via.json`.
3. Na aba **Lighting**:
   - **Global RGB:** ajuste brilho, modo (`Off` / `Solid Color`) e cor global.
   - **Per-Key RGB:** ligue **Per-Key Custom Colors**, use **Copy global color to all keys** para definir uma base e selecione **Edit row / group** (`Row 1`..`Row 5` ou `Underglow`) para escolher cor e ligar/desligar cada LED individualmente.

## Re-adicionar macros após o flash

Como o protocolo sobe de **VIA v9 → v13** e adiciona `VIA_EEPROM_CUSTOM_CONFIG_SIZE = 152`, a EEPROM será reinicializada na primeira inicialização. Suas 2 macros anteriores do backup estão registradas em `backup-current-bm60ec.json`:

- **Macro 0 (`M0`):** `Ctrl + Shift + Esc` (Gerenciador de Tarefas) — já mapeada na Camada 2 em `LWin` (`[4,1]`).
- **Macro 1 (`M1`):** Tap em `` ` `` (`KC_GRV`).

## Compilar localmente ou na nuvem

O workflow [`.github/workflows/build.yml`](.github/workflows/build.yml) corrige automaticamente a vírgula faltando no `keyboard.json` oficial da Rev1 no QMK (`scripts/patch_rev1_keyboard_json.py`), compila com `ghcr.io/qmk/qmk_cli` e disponibiliza o `.hex` + `.json` como artifact.
