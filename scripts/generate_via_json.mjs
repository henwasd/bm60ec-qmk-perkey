import fs from "node:fs";
import path from "node:path";

const LED_ROWS = [
  {
    label: "Row 1 (Esc, 1-0, -, =, Bspc)",
    leds: [
      [0, "Esc"], [1, "1"], [2, "2"], [3, "3"], [4, "4"], [5, "5"], [6, "6"],
      [7, "7"], [8, "8"], [9, "9"], [10, "0"], [11, "-"], [12, "="], [13, "Backspace"],
    ],
  },
  {
    label: "Row 2 (Tab, Q-P, [, ], \\)",
    leds: [
      [14, "Tab"], [15, "Q"], [16, "W"], [17, "E"], [18, "R"], [19, "T"], [20, "Y"],
      [21, "U"], [22, "I"], [23, "O"], [24, "P"], [25, "["], [26, "]"], [27, "\\"],
    ],
  },
  {
    label: "Row 3 (Caps, A-L, ;, ', Enter)",
    leds: [
      [28, "Caps"], [29, "A"], [30, "S"], [31, "D"], [32, "F"], [33, "G"], [34, "H"],
      [35, "J"], [36, "K"], [37, "L"], [38, ";"], [39, "'"], [40, "Enter"],
    ],
  },
  {
    label: "Row 4 (LShift, Z-/, RShift, Up)",
    leds: [
      [41, "LShift"], [42, "Z"], [43, "X"], [44, "C"], [45, "V"], [46, "B"], [47, "N"],
      [48, "M"], [49, ","], [50, "."], [51, "RShift"], [52, "Up"], [53, "/"],
    ],
  },
  {
    label: "Row 5 (Ctrl, Win, Alt, Space, Arrows)",
    leds: [
      [54, "LCtrl"], [55, "LWin"], [56, "LAlt"], [57, "Space"], [58, "Fn"],
      [59, "RAlt"], [60, "Left"], [61, "Down"], [62, "Right"],
    ],
  },
  {
    label: "Underglow (6 LEDs)",
    leds: [
      [63, "UG 1 (Right)"], [64, "UG 2"], [65, "UG 3"],
      [66, "UG 4"], [67, "UG 5"], [68, "UG 6 (Left)"],
    ],
  },
];

const totalLeds = LED_ROWS.reduce((sum, row) => sum + row.leds.length, 0);
if (totalLeds !== 69) throw new Error(`Expected 69 LEDs, got ${totalLeds}`);

const definition = {
  name: "BM60EC Rev1 (Per-Key RGB)",
  vendorId: "0x4B50",
  productId: "0xEF9C",
  matrix: { rows: 5, cols: 14 },
  keycodes: ["qmk_rgb_matrix_keycodes"],
  layouts: {
    keymap: [
      [
        "0,0", "0,1", "0,2", "0,3", "0,4", "0,5", "0,6",
        "0,7", "0,8", "0,9", "0,10", "0,11", "0,12", "0,13",
        "2,1",
        { x: 0.25 },
        "\n\n\n\n\n\n\n\n\ne0",
      ],
      [
        { w: 1.5 }, "1,0",
        "1,1", "1,2", "1,3", "1,4", "1,5", "1,6",
        "1,7", "1,8", "1,9", "1,10", "1,11", "1,12",
        { w: 1.5 }, "1,13",
      ],
      [
        { w: 1.75 }, "2,0",
        "2,2", "2,3", "2,4", "2,5", "2,6", "2,7",
        "2,8", "2,9", "2,10", "2,11", "2,12",
        { w: 2.25 }, "2,13",
      ],
      [
        { w: 2.25 }, "3,1",
        "3,2", "3,3", "3,4", "3,5", "3,6", "3,7",
        "3,8", "3,9", "3,10",
        { w: 1.75 }, "3,11",
        "3,12", "3,13",
      ],
      [
        { w: 1.25 }, "4,0",
        { w: 1.25 }, "4,1",
        { w: 1.25 }, "4,2",
        { w: 6.25 }, "4,6",
        "4,9", "4,10", "4,11", "4,12", "4,13",
      ],
    ],
  },
  menus: [
    {
      label: "Lighting",
      content: [
        {
          label: "Global RGB",
          content: [
            {
              label: "Brightness",
              type: "range",
              options: [0, 255],
              content: ["id_qmk_rgb_matrix_brightness", 3, 1],
            },
            {
              label: "Mode",
              type: "dropdown",
              options: [["Off", 0], ["Solid Color", 1]],
              content: ["id_qmk_rgb_matrix_effect", 3, 2],
            },
            {
              label: "Global Solid Color",
              type: "color",
              showIf: "{id_qmk_rgb_matrix_effect} != 0",
              content: ["id_qmk_rgb_matrix_color", 3, 4],
            },
          ],
        },
        {
          label: "Per-Key RGB",
          content: [
            {
              label: "Per-Key Custom Colors",
              type: "toggle",
              content: ["id_bm60_perkey_enable", 0, 1],
            },
            {
              label: "Underglow (6 LEDs)",
              type: "toggle",
              content: ["id_bm60_underglow_enable", 0, 2],
            },
            {
              label: "Copy global color to all keys",
              type: "button",
              options: [1],
              showIf: "{id_bm60_perkey_enable} == 1",
              content: ["id_bm60_copy_global", 0, 4],
            },
            {
              label: "Turn all keys on",
              type: "button",
              options: [1],
              showIf: "{id_bm60_perkey_enable} == 1",
              content: ["id_bm60_all_on", 0, 5],
            },
            {
              label: "Edit row / group",
              type: "dropdown",
              showIf: "{id_bm60_perkey_enable} == 1",
              options: LED_ROWS.map((row) => row.label),
              content: ["id_bm60_row_select", 0, 3],
            },
          ],
        },
        ...LED_ROWS.map((row, rowIndex) => ({
          label: row.label,
          showIf: `{id_bm60_perkey_enable} == 1 && {id_bm60_row_select} == ${rowIndex}`,
          content: row.leds.flatMap(([idx, name]) => [
            {
              label: `${name} color`,
              type: "color",
              content: [`id_bm60_led_c_${idx}`, 0, 10, idx],
            },
            {
              label: `${name} on`,
              type: "toggle",
              content: [`id_bm60_led_e_${idx}`, 0, 11, idx],
            },
          ]),
        })),
      ],
    },
  ],
};

const outPath = path.resolve(import.meta.dirname, "..", "bm60ec-rev1-perkey-via.json");
fs.writeFileSync(outPath, `${JSON.stringify(definition, null, 2)}\n`, "utf8");
console.log(`Wrote ${outPath} (${totalLeds} LEDs, ${definition.menus[0].content.length} sections)`);
