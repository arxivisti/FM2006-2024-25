// =============================================================================
// heads.h - hand-drawn heads, 16x18, sixteen haircuts x five views, and beards.
//
// The head is what tells 22 small men apart, so it is the one part of the body
// that is drawn by hand rather than built by the sprite forge.
//   . empty   o outline   S s d skin (light, base, shade)
//   H h j hair (light, base, shade)   g f clipped hair, the skin shows through
//   e eye   b headband
// Views: 0 toward the camera, 1 three-quarter right, 2 profile right,
//        3 three-quarter away, 4 away. The left-hand views are mirrored.
// Row 15 is the underside of the chin, columns 7 and 8 are the middle of the head.
// A beard is not another drawing: jaw, moustache, chin and lips have palette slots of
// their own, which are skin for most men. Only a long one sticks out below the chin.
// Original artwork, CC0-1.0.
// =============================================================================
#pragma once

#include "palette.h"

namespace px {

inline constexpr int kHeadW = 16, kHeadH = 18, kHeadViews = 5;
inline constexpr int kHeadMidX = 8, kHeadChin = 16; // the middle, and the first row below the head

// clang-format off
inline constexpr const char* kHeadArt[HS_COUNT][kHeadViews][kHeadH] = {
{ // bald
 {"................","................","................","................","....oooooooo....","...osSSSSssso...",
  "..osSSSSssssso..","..osSSssssssso..","..osssssssssso..","..osssssssssdo..","..ossessssesdo..","..ossessssesdo..",
  "..osssssssssdo..","...ossssssddo...","....ossssddo....",".....oooooo.....","................","................"},
 {"................","................","................","................","....oooooooo....","...osSSSSssso...",
  "..osSSSSssssso..","..osSSssssssso..","..osssssssssso..","..odssssssssso..","..oddssessseso..","..oddssessseso..",
  "..odssssssssso..","...odsssssdso...","....oddsssso....",".....oooooo.....","................","................"},
 {"................","................","................","................","....oooooooo....","...osSSSSssso...",
  "..osSSSSssssso..","..osSSssssssso..","..osssssssssso..","..odssssssssso..","..oddsdsssseso..","..oddsddsssesso.",
  "..odddssssssso..","...odddsssddo...","....odddssso....",".....oooooo.....","................","................"},
 {"................","................","................","................","....oooooooo....","...osSSSSssso...",
  "..osSSSSssssso..","..osSSssssssso..","..osssssssssso..","..osssssssssso..","..ossssssssdso..","..odssssssddso..",
  "..odsssssssdso..","...oddssssdso...","....oddddddo....",".....oooooo.....","................","................"},
 {"................","................","................","................","....oooooooo....","...osSSSSssso...",
  "..osSSSSssssso..","..osSSssssssso..","..osssssssssso..","..osssssssssdo..","..osssssssssdo..","..odssssssssdo..",
  "..odsssssssddo..","...oddssssddo...","....oddddddo....",".....oooooo.....","................","................"},
},
{ // short
 {"................","................","................","................","....oooooooo....","...ohHHHhhhho...",
  "..ohHHHhhhhhho..","..ohHhhhhhhhjo..","..ohhhhhhhhhjo..","..ohhjjjssssjo..","..ojsessssesjo..","..ossessssesdo..",
  "..osssssssssdo..","...ossssssddo...","....ossssddo....",".....oooooo.....","................","................"},
 {"................","................","................","................","....oooooooo....","...ohHHHhhhho...",
  "..ohHHHhhhhhho..","..ohHhhhhhhhho..","..ohhhhhhhhhjo..","..ohhhjjjsssjo..","..ohhjsessseso..","..ohjdsessseso..",
  "..ojjdssssssso..","...ojdsssssso...","....oddsssso....",".....oooooo.....","................","................"},
 {"................","................","................","................","....oooooooo....","...ohHHHhhhho...",
  "..ohHHHhhhhhho..","..ohHhhhhhhhho..","..ohhhhhhhhhjo..","..ohhhhhhjjsso..","..ohhhhjssseso..","..ohhhhdsssesso.",
  "..ojhhjdssssso..","...ojjjdssddo...","....ojddssso....",".....oooooo.....","................","................"},
 {"................","................","................","................","....oooooooo....","...ohHHHhhhho...",
  "..ohHHHhhhhhho..","..ohHhhhhhhhho..","..ohhhhhhhhhho..","..ohhhhhhhhhjo..","..ohhhhhhhhjso..","..ohhhhhhhjdso..",
  "..ojhhhhhhjsso..","...ojjhhhjjso...","....ojjjdddo....",".....oooooo.....","................","................"},
 {"................","................","................","................","....oooooooo....","...ohHHHhhhho...",
  "..ohHHHhhhhhho..","..ohHhhhhhhhjo..","..ohhhhhhhhhjo..","..ohhhhhhhhhjo..","..ohhhhhhhhhjo..","..odhhhhhhhjdo..",
  "..ojhhhhhhjjjo..","...ojjhhhjjjo...","....odsssddo....",".....oooooo.....","................","................"},
},
{ // medium: a mop over ears and forehead
 {"................","................","................","................","....oooooooo....","...ohHHHHhhho...",
  "..ohHHHHhhhhho..",".ohHHhhhhhhhhjo.",".ohHhhhjjhhhhjo.",".ohhhjssssjhhjo.",".ohjsessssesjjo.",".ohjsessssesjjo.",
  ".ojjssssssssjjo.","..oossssssddoo..","....ossssddo....",".....oooooo.....","................","................"},
 {"................","................","................","................","....oooooooo....","...ohHHHHhhho...",
  "..ohHHHHhhhhho..",".ohHHhhhhhhhhjo.",".ohHhhhhhjjhhjo.",".ohhhhhjssssjjo.",".ohhhjsessseso..",".ohhhjsessseso..",
  ".ojhhjssssssso..","..ojjjsssssso...","...ooodsssso....",".....oooooo.....","................","................"},
 {"................","................","................","................","....oooooooo....","...ohHHHHhhho...",
  "..ohHHHHhhhhho..",".ohHHhhhhhhhhjo.",".ohHhhhhhhhhhjo.",".ohhhhhhhjjsso..",".ohhhhhhjsseso..",".ohhhhhhjssesso.",
  ".ojhhhhjjsssso..","..ojjhhjjsddo...","...oojjjdsso....",".....oooooo.....","................","................"},
 {"................","................","................","................","....oooooooo....","...ohHHHHhhho...",
  "..ohHHHHhhhhho..",".ohHHhhhhhhhhjo.",".ohHhhhhhhhhhjo.",".ohhhhhhhhhhhjo.",".ohhhhhhhhhhjjo.",".ohhhhhhhhhjjso.",
  ".ojhhhhhhhhjjo..","..ojjhhhhhjjo...","...oojjjjjoo....",".....oooooo.....","................","................"},
 {"................","................","................","................","....oooooooo....","...ohHHHHhhho...",
  "..ohHHHHhhhhho..",".ohHHhhhhhhhhjo.",".ohHhhhhhhhhhjo.",".ohhhhhhhhhhhjo.",".ohhhhhhhhhhhjo.",".ohhhhhhhhhhjjo.",
  ".ojhhhhhhhhjjjo.","..ojjhhhhhjjjo..","...oojjjjjjoo...",".....oooooo.....","................","................"},
},
{ // long, down to the shoulders
 {"................","................","................","................","....oooooooo....","...ohHHhHHhho...",
  "..ohHHhjhHhhho..","..ohHhhjjhhhho..","..ohhjjssjjhho..","..ohjssssssjho..","..ohsessssesjo..","..ohsessssesjo..",
  "..ohjssssssjjo..",".ohhjssssddjhjo.",".ohjjossddojjjo.",".ohjo.oooo.ojjo.","..oo........oo..","................"},
 {"................","................","................","................","....oooooooo....","...ohHHhhhhho...",
  "..ohHHhhhhhhho..","..ohHhhhjhhhho..","..ohhhhjsjhhho..","..ohhhjsssssjo..","..ohhjsessseso..","..ohhjsessseso..",
  ".ohhjjssssssso..",".ohhhjsssssso...",".ohhhjodssso....",".ohhjo.oooo.....","..ooo...........","................"},
 {"................","................","................","................","....oooooooo....","...ohHHhhhhho...",
  "..ohHHhhhhhhho..","..ohHhhhhhhhho..","..ohhhhhhhhhjo..","..ohhhhhhjjsso..","..ohhhhhjsseso..","..ohhhhhjssesso.",
  ".ohhhhhjssssso..",".ohhhhjjssddo...",".ohhhhjodsso....",".ohhhjo.oooo....","..oooo..........","................"},
 {"................","................","................","................","....oooooooo....","...ohHHhhhhho...",
  "..ohHHhhhhhhho..","..ohHhhhhhhhho..","..ohhhhhhhhhho..","..ohhhhhhhhhjo..","..ohhhhhhhhjso..","..ohhhhhhhhjso..",
  "..ohhhhhhhhjso..","..ohhhhhhhjdo...","..ohhhhhhhjo....","..ojhhhhhjo.....","...ooooooo......","................"},
 {"................","................","................","................","....oooooooo....","...ohHHhhhhho...",
  "..ohHHhhhhhhho..","..ohHhhhhhhhjo..","..ohhhhhhhhhjo..","..ohhhhhhhhhjo..","..ohhhhhhhhhjo..","..ohhhhhhhhhjo..",
  "..ohhhhhhhhjjo..","..ohhhhhhhhjjo..","..ojhhhhhhjjjo..","...ojjhhhjjjo...","....oooooooo....","................"},
},
{ // afro
 {"....oooooooo....","..oohHhHhHhhoo..",".ohHhHhhHhhHhjo.",".oHhHhhjhHhhhjo.","ohHhhHhhhhjhHhjo","oHhjhhhHhhhhhhjo",
  "ohhhHhjhhhHhjhjo","ohjhhhhjhjhhhhjo","ohhhjhjjjjjhjhjo","ohjhjssssssjhjjo","ohhjsessssesjhjo",".ojjsessssesjjo.",
  ".oojssssssssjoo.","...ossssssddo...","....ossssddo....",".....oooooo.....","................","................"},
 {"....oooooooo....","..oohHhHhHhhoo..",".ohHhHhhHhhHhjo.",".oHhHhhjhHhhhjo.","ohHhhHhhhhjhHhjo","oHhjhhhHhhhhhhjo",
  "ohhhHhjhhhHhjhjo","ohjhhhhjhjhhhjjo","ohhhjhhjhjjjjjjo","ohjhhjhjssssssjo","ohhhjjsesssesjo.",".ohhjdsessseso..",
  ".oojjdssssssso..","...oodsssssso...","....oddsssso....",".....oooooo.....","................","................"},
 {"....oooooooo....","..oohHhHhHhhoo..",".ohHhHhhHhhHhjo.",".oHhHhhjhHhhhjo.","ohHhhHhhhhjhHhjo","oHhjhhhHhhhhhhjo",
  "ohhhHhjhhhHhjhjo","ohjhhhhjhjhhhjjo","ohhhjhhhhjhjjjjo","ohjhhjhhjhjjssso","ohhjhhhjssseso..",".ohhhjhdsssesso.",
  ".oojhhjdssssso..","...oojjdssddo...","....oodddsso....",".....oooooo.....","................","................"},
 {"....oooooooo....","..oohHhHhHhhoo..",".ohHhHhhHhhHhjo.",".oHhHhhjhHhhhjo.","ohHhhHhhhhjhHhjo","oHhjhhhHhhhhhhjo",
  "ohhhHhjhhhHhjhjo","ohjhhhhjhjhhhjjo","ohhhjhhhhjhhhjjo","ohjhhjhhjhhhjhjo","ohhjhhhjhhhjjso.",".ohhhjhhhjhjdo..",
  ".oojhhjhhhjjso..","...oojjhjjjso...","....oojjdddo....",".....oooooo.....","................","................"},
 {"....oooooooo....","..oohHhHhHhhoo..",".ohHhHhhHhhHhjo.",".oHhHhhjhHhhhjo.","ohHhhHhhhhjhHhjo","oHhjhhhHhhhhhhjo",
  "ohhhHhjhhhHhjhjo","ohjhhhhjhjhhhjjo","ohhhjhhhhjhhhjjo","ohjhhjhhjhhhjhjo","ohhjhhhjhhhjhhjo",".ohhhjhhhjhhjjo.",
  ".oojhhjhhhjhjoo.","...oojjhjjjoo...","....ooddddoo....",".....oooooo.....","................","................"},
},
{ // headband
 {"................","................","................","................","....oooooooo....","...ohHHHhhhho...",
  "..ohHHHhhhhhho..","..ohHhhhhhhhjo..","..obbbbbbbbbbo..","..ohssssssssjo..","..ohsessssesjo..","..ojsessssesjo..",
  "..ojssssssssjo..","...ossssssddo...","....ossssddo....",".....oooooo.....","................","................"},
 {"................","................","................","................","....oooooooo....","...ohHHHhhhho...",
  "..ohHHHhhhhhho..","..ohHhhhhhhhho..","..obbbbbbbbbbo..","..ohhhjsssssso..","..ohhjsessseso..","..ohhjsessseso..",
  "..ojjjssssssso..","...ojdsssssso...","....oddsssso....",".....oooooo.....","................","................"},
 {"................","................","................","................","....oooooooo....","...ohHHHhhhho...",
  "..ohHHHhhhhhho..","..ohHhhhhhhhho..","..obbbbbbbbbbo..","..ohhhhhjsssso..","..ohhhhjssseso..","..ohhhhdsssesso.",
  "..ohhhjdssssso..","...ojjjdssddo...","....ojddssso....",".....oooooo.....","................","................"},
 {"................","................","................","................","....oooooooo....","...ohHHHhhhho...",
  "..ohHHHhhhhhho..","..ohHhhhhhhhho..","..obbbbbbbbbbo..","..ohhhhhhhhhjo..","..ohhhhhhhhjso..","..ohhhhhhhjdso..",
  "..ohhhhhhhjsso..","...ojjhhhjjso...","....ojjjdddo....",".....oooooo.....","................","................"},
 {"................","................","................","................","....oooooooo....","...ohHHHhhhho...",
  "..ohHHHhhhhhho..","..ohHhhhhhhhjo..","..obbbbbbbbbbo..","..ohhhhhhhhhjo..","..ohhhhhhhhhjo..","..ohhhhhhhhjjo..",
  "..ojhhhhhhjjjo..","...ojjhhhjjjo...","....odsssddo....",".....oooooo.....","................","................"},
},
{ // clipped all over
 {"................","................","................","................","....oooooooo....","...oggggffffo...",
  "..ogggggfffffo..","..ogggfffffffo..","..ofssssssssfo..","..osssssssssdo..","..ossessssesdo..","..ossessssesdo..",
  "..osssssssssdo..","...ossssssddo...","....ossssddo....",".....oooooo.....","................","................"},
 {"................","................","................","................","....oooooooo....","...oggggffffo...",
  "..ogggggfffffo..","..ogggfffffffo..","..offffsssssso..","..offdssssssso..","..ofdssessseso..","..oddssessseso..",
  "..odssssssssso..","...odssssssso...","....oddsssso....",".....oooooo.....","................","................"},
 {"................","................","................","................","....oooooooo....","...oggggffffo...",
  "..ogggggfffffo..","..ogggfffffffo..","..offfffffssso..","..offfffdsssso..","..offffdssseso..","..offfddsssesso.",
  "..odddssssssso..","...odddsssddo...","....odddssso....",".....oooooo.....","................","................"},
 {"................","................","................","................","....oooooooo....","...oggggffffo...",
  "..ogggggfffffo..","..ogggfffffffo..","..oggffffffffo..","..offfffffffso..","..offffffffdso..","..offfffffddso..",
  "..odfffffdssso..","...oddssssdso...","....oddddddo....",".....oooooo.....","................","................"},
 {"................","................","................","................","....oooooooo....","...oggggffffo...",
  "..ogggggfffffo..","..ogggfffffffo..","..oggffffffffo..","..offffffffffo..","..offffffffffo..","..odffffffffdo..",
  "..odsffffffsdo..","...odssssssdo...","....oddddddo....",".....oooooo.....","................","................"},
},
{ // bald on top, hair round the sides
 {"................","................","................","................","....oooooooo....","...osSSSSssso...",
  "..osSSSSssssso..","..ojSSSsssssjo..","..ohsSssssssjo..","..ohjssssssjjo..","..ohsessssesjo..","..ojsessssesjo..",
  "..osssssssssdo..","...ossssssddo...","....ossssddo....",".....oooooo.....","................","................"},
 {"................","................","................","................","....oooooooo....","...osSSSSssso...",
  "..ojSSSSssssso..","..ohjSSsssssso..","..ohhjssssssso..","..ohhhjsssssso..","..ohhjsessseso..","..ohjdsessseso..",
  "..ojjdssssssso..","...ojdsssssso...","....oddsssso....",".....oooooo.....","................","................"},
 {"................","................","................","................","....oooooooo....","...osSSSSssso...",
  "..ojSSSSssssso..","..ohjjSsssssso..","..ohhhjjssssso..","..ohhhhhjsssso..","..ohhhhjssseso..","..ohhhhdsssesso.",
  "..ojhhjdssssso..","...ojjjdssddo...","....ojddssso....",".....oooooo.....","................","................"},
 {"................","................","................","................","....oooooooo....","...osSSSSssso...",
  "..osSSSSssssso..","..ojsSsssssjso..","..ohjsssssjhso..","..ohhjjjjjhhjo..","..ohhhhhhhhjso..","..ohhhhhhhjdso..",
  "..ojhhhhhhjsso..","...ojhhhhjjso...","....ojjjdddo....",".....oooooo.....","................","................"},
 {"................","................","................","................","....oooooooo....","...osSSSSssso...",
  "..osSSSSssssso..","..ojsSSssssjjo..","..ohjsssssjhjo..","..ohhjjjjjhhjo..","..ohhhhhhhhhjo..","..odhhhhhhhjdo..",
  "..ojhhhhhhjjjo..","...ojjhhhjjjo...","....odsssddo....",".....oooooo.....","................","................"},
},
{ // long on top, clipped sides
 {"................","................","....oooooooo....","...ohHHHHhhho...","..ohHHHHhhhhho..","..ohHHhhhhhhjo..",
  "..ofHhhhhhhhfo..","..offhhhhhhjfo..","..ofsjhhhjjsfo..","..ofssssssssfo..","..ofsessssesfo..","..ossessssesdo..",
  "..osssssssssdo..","...ossssssddo...","....ossssddo....",".....oooooo.....","................","................"},
 {"................","................",".....oooooooo...","....ohHHHhhhho..","...ohHHHhhhhhho.","..ohHHHhhhhhhjo.",
  "..ohHhhhhhhhhjo.","..offhhhhhhhjo..","..offfhhhjjjso..","..offfjsssssso..","..offdsessseso..","..offdsessseso..",
  "..offdssssssso..","...ofdsssssso...","....oddsssso....",".....oooooo.....","................","................"},
 {"................","................",".......oooooo...",".....oohHHHhho..","....ohHHHhhhhho.","...ohHHhhhhhhjo.",
  "..ohHhhhhhhhhjo.","..offhhhhhhhjo..","..offffhhhjjso..","..offfffjsssso..","..offfffssseso..","..offffdsssesso.",
  "..offfddssssso..","...offddssddo...","....oddddsso....",".....oooooo.....","................","................"},
 {"................","................",".....oooooooo...","....ohHHHhhhho..","...ohHHHhhhhhho.","..ohHHhhhhhhhjo.",
  "..ohHhhhhhhhjo..","..ohhhhhhhhhjo..","..offhhhhhhffo..","..offffhhfffso..","..offffffffdso..","..offfffffddso..",
  "..offfffffdsso..","...offfffddso...","....oddddddo....",".....oooooo.....","................","................"},
 {"................","................","....oooooooo....","...ohHHHHhhho...","..ohHHHhhhhhho..","..ohHHhhhhhhjo..",
  "..ohHhhhhhhhjo..","..ohhhhhhhhhjo..","..offhhhhhhffo..","..offfhhhhfffo..","..offffffffffo..","..offffffffffo..",
  "..offffffffddo..","...offffffddo...","....odsssddo....",".....oooooo.....","................","................"},
},
{ // curls on top, clipped sides
 {"................","................","....ooo.oooo....","...oHhhoHhhjo...","..ohHhjhhHhhjo..","..oHhjhHhjhhjo..",
  "..ohjhhhjhhjho..","..ofhHhjhhHjfo..","..ofjhjhhjhjfo..","..ofsjsjjsjsfo..","..ofsessssesfo..","..ossessssesdo..",
  "..osssssssssdo..","...ossssssddo...","....ossssddo....",".....oooooo.....","................","................"},
 {"................","................",".....ooo.oooo...","....oHhhoHhhjo..","...ohHhjhhHhhjo.","..oHhjhHhjhhjho.",
  "..ohjhhhjhhHhjo.","..offhHhjhhjho..","..offfjhhjhjso..","..offfjsjsssso..","..offdsessseso..","..offdsessseso..",
  "..offdssssssso..","...ofdsssssso...","....oddsssso....",".....oooooo.....","................","................"},
 {"................","................","......ooo.ooo...","....ooHhhoHhjo..","...oHhjhhHhhhjo.","..oHhhhHhjhhjho.",
  "..ohjhHhhhjhhjo.","..offhhjhhhHjo..","..offffjhhjhso..","..offfffjsjsso..","..offfffssseso..","..offffdsssesso.",
  "..offfddssssso..","...offddssddo...","....oddddsso....",".....oooooo.....","................","................"},
 {"................","................",".....ooo.oooo...","....oHhhoHhhjo..","...ohHhjhhHhhjo.","..oHhjhHhjhhjho.",
  "..ohjhhhjhhhjo..","..ohhHhjhhHjho..","..offjhhhjhjfo..","..offffjhjffso..","..offffffffdso..","..offfffffddso..",
  "..offfffffdsso..","...offfffddso...","....oddddddo....",".....oooooo.....","................","................"},
 {"................","................","....ooo.oooo....","...oHhhoHhhjo...","..ohHhjhhHhhjo..","..oHhjhHhjhhjo..",
  "..ohjhhhjhhjho..","..ohhHhjhhHjjo..","..offjhhjhhjfo..","..offfjhhjfffo..","..offffffffffo..","..offffffffffo..",
  "..offffffffddo..","...offffffddo...","....odsssddo....",".....oooooo.....","................","................"},
},
{ // tied up
 {"................","......oooo......",".....ohHhjo.....",".....ohhhjo.....","....oojjjjoo....","...ohHHhhhhho...",
  "..ohHhjhhjhhjo..","..ohhjhhjhhjjo..","..ohjhhjhhjhjo..","..ojjssssssjjo..","..ojsessssesjo..","..ossessssesdo..",
  "..osssssssssdo..","...ossssssddo...","....ossssddo....",".....oooooo.....","................","................"},
 {"................","....oooo........","...ohHhjo.......","...ohhhjo.......","...oojjjooooo...","...ohHhhhhhho...",
  "..ohHhhhjhhhho..","..ohhhjhhjhhjo..","..ohhjhhjhhjso..","..ohjhhjssssso..","..ohhjsessseso..","..ohjdsessseso..",
  "..ojjdssssssso..","...ojdsssssso...","....oddsssso....",".....oooooo.....","................","................"},
 {"................","................","................","................","....oooooooo....",".oooohHhhhhho...",
  "ohHhjhHhhhhhho..","ohhhjjhhhjhhjo..","ohhjojhhjhhjso..",".oooohhjhhjsso..","..ohhhhjssseso..","..ohhhjdsssesso.",
  "..ojhjjdssssso..","...ojjddssddo...","....oddddsso....",".....oooooo.....","................","................"},
 {"................","................","................","................","....oooooooo....","...ohHHhhhhho...",
  "..ohHhhhhhhhho..","..ohhjhhjhhhjo..","..ohhoooohhhjo..","..ohoHhhjohhjo..","..ohohhhjohjso..","..ohohhjjojdso..",
  "..ojjoooojjsso..","...ojjhhjjjso...","....ojjjdddo....",".....oooooo.....","................","................"},
 {"................","................","................","................","....oooooooo....","...ohHHhhhhho...",
  "..ohHhhjhhhhjo..","..ohhjoooojhjo..","..ohjoHhhjojjo..","..ohhohhhjohjo..","..ohjohhjjojjo..","..ohhjoooojhjo..",
  "..ojhhhhhhjjjo..","...ojjhhhjjjo...","....odsssddo....",".....oooooo.....","................","................"},
},
{ // dreadlocks and braids
 {"................","................","................","....oooooooo....","...oHhjHhjHho...","..oHhjhHjhHhjo..",
  ".ooHjhHhjhHjhoo.",".ohjhHhjhHhjhjo.",".ohjhjhhjhjhjho.",".ohjjsjsjsjsjho.",".ohjsessssesjho.",".ohjsessssesjho.",
  ".ohjssssssssjho.",".ohjossssddojho.",".ojo.ossddo.ojo.","..o...oooo...o..","................","................"},
 {"................","................","................","....oooooooo....","...oHhjHhjHho...","..oHhjhHjhHhjo..",
  "..oHjhHhjhHjho..",".oohjhHhjhhjjo..",".ohhjhjhhjhjso..",".ohjhjhjsjssso..",".ohjhjsessseso..",".ohjhjsessseso..",
  ".ohjhjssssssso..",".ohjhjsssssso...",".ojojodsssso....","..o.o.ooooo.....","................","................"},
 {"................","................","................","....oooooooo....","...oHhjHhjHho...","..oHhjhHjhHhjo..",
  "..oHjhHhjhHjho..",".oohjhHhjhhjjo..",".ohhjhjhhjhjso..",".ohjhjhhjhjsso..",".ohjhjhjssseso..",".ohjhjhdsssesso.",
  ".ohjhjhdssssso..",".ohjhjhdssddo...",".ojojojdsso.....","..o.o.o.ooo.....","................","................"},
 {"................","................","................","....oooooooo....","...oHhjHhjHho...","..oHhjhHjhHhjo..",
  "..oHjhHhjhHjho..",".oohjhHhjhhjhoo.",".ohhjhjhhjhjhjo.",".ohjhjhhjhjhjho.",".ohjhjhjhjhjsjo.",".ohjhjhjhjhjsjo.",
  ".ohjhjhjhjhjdo..",".ohjhjhjhjhjo...",".ojojojojojo....","..o.o.o.o.o.....","................","................"},
 {"................","................","................","....oooooooo....","...oHhjHhjHho...","..oHhjhHjhHhjo..",
  ".ooHjhHhjhHjhoo.",".ohjhHhjhHhjhjo.",".ohjhjhhjhjhjho.",".ohjhjhjhjhjhjo.",".ohjhjhjhjhjhjo.",".ohjhjhjhjhjhjo.",
  ".ohjhjhjhjhjhjo.",".ohjhjhjhjhjhjo.",".ojojojojojojo..","..o.o.o.o.o.o...","................","................"},
},
{ // a crest
 {"................","......oooo......",".....oHHhjo.....",".....oHhhjo.....","....ooHhhjoo....","...offHhhjffo...",
  "..offfHhhjfffo..","..offshhhjsffo..","..offssjjsssfo..","..ofssssssssfo..","..ofsessssesfo..","..ossessssesdo..",
  "..osssssssssdo..","...ossssssddo...","....ossssddo....",".....oooooo.....","................","................"},
 {"................","................","......oooooo....","....ooHHhhhho...","...ohHhhhhhhjo..","...ohhhhhhhjfo..",
  "..offjhhhjjffo..","..offffjjfffso..","..offfffffssso..","..offffsssssso..","..offdsessseso..","..offdsessseso..",
  "..offdssssssso..","...ofdsssssso...","....oddsssso....",".....oooooo.....","................","................"},
 {"................","......oooooo....","....oohHHhhho...","...ohHHhhhhhjo..","..ohHhhhhhhhjo..","..ohhhhhhhhjjo..",
  "..ohjjjjjjjffo..","..offffffffsso..","..offffffffsso..","..offfffffssso..","..offfffssseso..","..offffdsssesso.",
  "..offfddssssso..","...offddssddo...","....oddddsso....",".....oooooo.....","................","................"},
 {"................","................","......oooooo....","....ooHHhhhho...","...ohHhhhhhhjo..","...ohhhhhhhjfo..",
  "..offjhhhjjffo..","..offfjhhjfffo..","..offffhhffffo..","..offffjhffdso..","..offffffffdso..","..offfffffddso..",
  "..offfffffdsso..","...offfffddso...","....oddddddo....",".....oooooo.....","................","................"},
 {"................","......oooo......",".....oHHhjo.....",".....oHhhjo.....","....ooHhhjoo....","...offHhhjffo...",
  "..offfHhhjfffo..","..offfhhhjfffo..","..offfhhhjfffo..","..offfhhjjfffo..","..offfjhjjfffo..","..offffjjffffo..",
  "..offffffffddo..","...offffffddo...","....odsssddo....",".....oooooo.....","................","................"},
},
{ // stiff with gel, in points
 {"................","................","....o..oo..o....","...oHooHhooho...","..ooHHoHHhhhjo..","..oHHHhHhhhhjo..",
  "..ohHhhhhhhhjo..","..ohhjhhjhhhjo..","..ohjsjjsjjhjo..","..ojssssssssjo..","..ojsessssesjo..","..ossessssesdo..",
  "..osssssssssdo..","...ossssssddo...","....ossssddo....",".....oooooo.....","................","................"},
 {"................","................","....o..oo..oo...","...oHooHhoohho..","..ooHHoHHhhhhjo.","..oHHHhHhhhhhjo.",
  "..ohHhhhhhhhhjo.","..ohhhhjhhjhjo..","..ohhhjjsjjsjo..","..ohhhjsssssso..","..ohhjsessseso..","..ohjdsessseso..",
  "..ojjdssssssso..","...ojdsssssso...","....oddsssso....",".....oooooo.....","................","................"},
 {"................","................","......o..o..o...",".....oHooHooho..","...ooHHoHHhhhjo.","..oHHHhHhhhhhjo.",
  "..ohHhhhhhhhhjo.","..ohHhhhhhhjjo..","..ohhhhhhhjjso..","..ohhhhhhjjsso..","..ohhhhjssseso..","..ohhhhdsssesso.",
  "..ojhhjdssssso..","...ojjjdssddo...","....ojddssso....",".....oooooo.....","................","................"},
 {"................","................","....o..oo..o....","...oHooHhooho...","..ooHHoHHhhhjo..","..oHHHhHhhhhho..",
  "..ohHhhhhhhhho..","..ohhhjhhhjhjo..","..ohhhhhhhhhho..","..ohhhhhhhhhjo..","..ohhhhhhhhjso..","..ohhhhhhhjdso..",
  "..ojhhhhhhjsso..","...ojjhhhjjso...","....ojjjdddo....",".....oooooo.....","................","................"},
 {"................","................","....o..oo..o....","...oHooHhooho...","..ooHHoHHhhhjo..","..oHHHhHhhhhjo..",
  "..ohHhhhhhhhjo..","..ohhhjhhjhhjo..","..ohhhhhhhhhjo..","..ohhhhhhhhhjo..","..ohhhhhhhhhjo..","..odhhhhhhhjdo..",
  "..ojhhhhhhjjjo..","...ojjhhhjjjo...","....odsssddo....",".....oooooo.....","................","................"},
},
{ // curls down to the shoulders
 {"................","................","....oooooooo....","..oohHhhHhhhoo..",".ohHhjhHhjhHhjo.",".oHhjhHhhjhhhjo.",
  "ohhjhHhjhhHhjhjo","oHhhjhhhjhhhhjho",".ojhhjjsjjsjhho.","oHhjhjssssjjhhjo","ohhjsessssesjhjo",".ojhsessssesjho.",
  "ohhjssssssssjhho","ohjhjssssddjhjjo","ojhhjossddojhjjo",".ojhjoooooojhjo.","..ojjo....ojjo..","...oo......oo..."},
 {"................","................","....oooooooo....","..oohHhhHhhhoo..",".ohHhjhHhjhHhjo.",".oHhjhHhhjhhhjo.",
  "ohhjhHhjhhHhjhjo","oHhhjhhhjhhhjhjo",".ojhhjhhjjsjjso.","oHhjhhjhjssssso.","ohhjhhsessseso..",".ojhhjsessseso..",
  "ohhjhjssssssso..","ohjhhjjssssso...","ojhhjhjdssso....",".ojhjhjoooo.....","..ojjjo.........","...ooo.........."},
 {"................","................","....oooooooo....","..oohHhhHhhhoo..",".ohHhjhHhjhHhjo.",".oHhjhHhhjhhhjo.",
  "ohhjhHhjhhHhjhjo","oHhhjhhhjhhhjhjo",".ojhhjhhjhhjjso.","oHhjhhjhhjhjsso.","ohhjhhjhssseso..",".ojhhjhjsssesso.",
  "ohhjhhjjssssso..","ohjhhjhjssddo...","ojhhjhjjddso....",".ojhjhjhoooo....","..ojjjjo........","...oooo........."},
 {"................","................","....oooooooo....","..oohHhhHhhhoo..",".ohHhjhHhjhHhjo.",".oHhjhHhhjhhhjo.",
  "ohhjhHhjhhHhjhjo","oHhhjhhhjhhhjhjo",".ojhhjhhjhhjhho.","oHhjhhjhhjhhjhjo","ohhjhhjhhjhhjso.",".ojhhjhhjhhjhso.",
  "ohhjhhjhhjhhjso.","ohjhhjhhjhhjho..","ojhhjhhjhhjhjo..",".ojhjhhjhhjjo...","..ojjhjjhjjo....","...oooooooo....."},
 {"................","................","....oooooooo....","..oohHhhHhhhoo..",".ohHhjhHhjhHhjo.",".oHhjhHhhjhhhjo.",
  "ohhjhHhjhhHhjhjo","oHhhjhhhjhhhjhjo",".ojhhjhhjhhjhho.","oHhjhhjhhjhhjhjo","ohhjhhjhhjhhjhjo",".ojhhjhhjhhjhho.",
  "ohhjhhjhhjhhjhjo","ohjhhjhhjhhjhjjo","ojhhjhhjhhjhhjjo",".ojhjhhjhhjhjjo.","..ojjhjjhjjhjo..","...oooooooooo..."},
},
{ // parted in the middle, falling to both sides
 {"................","................","................","................","....oooooooo....","...ohHHjjHHho...",
  "..ohHHhjjhHHho..",".ohHHhjssjhHHho.",".ohHhjssssjhHho.",".ohHjssssssjhjo.",".ohhsessssesjjo.",".ohjsessssesjjo.",
  ".ojjssssssssjjo.","..oossssssddoo..","....ossssddo....",".....oooooo.....","................","................"},
 {"................","................","................","................","....oooooooo....","...ohHHHhjHho...",
  "..ohHHHhhjjHho..",".ohHHhhhhjsjhho.",".ohHhhhhjsssjho.",".ohhhhhjssssjjo.",".ohhhjsessseso..",".ohhhjsessseso..",
  ".ojhhjssssssso..","..ojjjsssssso...","...ooodsssso....",".....oooooo.....","................","................"},
 {"................","................","................","................","....oooooooo....","...ohHHHHhhho...",
  "..ohHHHHhhhhho..",".ohHHhhhhhhhhjo.",".ohHhhhhhhjjhjo.",".ohhhhhhhjssjo..",".ohhhhhhjsseso..",".ohhhhhhjssesso.",
  ".ojhhhhjjsssso..","..ojjhhjjsddo...","...oojjjdsso....",".....oooooo.....","................","................"},
 {"................","................","................","................","....oooooooo....","...ohHHjHhhho...",
  "..ohHHhjhhhhho..",".ohHHhhjhhhhhjo.",".ohHhhhhhhhhhjo.",".ohhhhhhhhhhhjo.",".ohhhhhhhhhhjjo.",".ohhhhhhhhhjjso.",
  ".ojhhhhhhhhjjo..","..ojjhhhhhjjo...","...oojjjjjoo....",".....oooooo.....","................","................"},
 {"................","................","................","................","....oooooooo....","...ohHHjHHhho...",
  "..ohHHhjhHhhho..",".ohHHhjhhhhhhjo.",".ohHhhhjhhhhhjo.",".ohhhhhhhhhhhjo.",".ohhhhhhhhhhhjo.",".ohhhhhhhhhhjjo.",
  ".ojhhhhhhhhjjjo.","..ojjhhhhhjjjo..","...oojjjjjjoo...",".....oooooo.....","................","................"},
},
};

// Hair with some length does not run as fast as its owner: with every step its ends fly up, half a
// beat behind him. The lower part of these cuts once more, one pixel higher and further out.
inline constexpr int kSwayFrom = 11, kSwayRows = kHeadH - kSwayFrom;
inline constexpr const char* kSwayArt[4][kHeadViews][kSwayRows] = {
{ // medium, and parted in the middle
 {"ohjjsessssesjjjo",".oojssssssssjoo.","...ossssssddo...","....ossssddo....",".....oooooo.....","................","................"},
 {"ohhhhjsessseso..","ojjhjjssssssso..",".ooojdsssssso...","....oddsssso....",".....oooooo.....","................","................"},
 {"ohhhhhhhjssesso.","ojjhhhhjjsssso..",".ooojhjjjsddo...","....ojjddsso....",".....oooooo.....","................","................"},
 {"ohhhhhhhhhhjjso.","ojjhhhhhhhjjjo..",".oojjjhhjjjoo...","....ojjjdddo....",".....oooooo.....","................","................"},
 {"ohhhhhhhhhhhjjjo","ojjhhhhhhhhjjjjo",".oojjhhhhjjjjoo.","....oojjjjoo....",".....oooooo.....","................","................"},
},
{ // long
 {"..ohsessssesjo..",".ohhjssssssjhjo.","ohhjjssssddjjhjo","ohjo.ossddo.ojjo",".oo..oooooo..oo.","................","................"},
 {".ohhhjsessseso..","ohhhjjssssssso..","ohhhjjsssssso...","ohhjo.odssso....",".ooo...oooo.....","................","................"},
 {".ohhhhhhjssesso.","ohhhhhhjssssso..","ohhhhhjjssddo...","ohhhjo.odsso....",".oooo...oooo....","................","................"},
 {".ohhhhhhhhhjso..","ohhhhhhhhhhjso..","ohhhhhhhhhjdo...","ojhhhhhhhjo.....",".oooooooooo.....","................","................"},
 {".ohhhhhhhhhhhjo.",".ohhhhhhhhhhjjo.",".ojhhhhhhhhjjjo.","..ojjhhhhjjjjo..","...oooooooooo...","................","................"},
},
{ // dreadlocks and braids
 {".ohjsessssesjho.","ohjjssssssssjjho","ojo.ossssddo.ojo",".o...ossddo...o.","......oooo......","................","................"},
 {"ohjhjjsessseso..","ohjhjjssssssso..","ojojojsssssso...",".o.o.odsssso....","......ooooo.....","................","................"},
 {"ohjhjhjdsssesso.","ohjhjhjdssssso..","ojojojodssddo...",".o.o.o.odsso....","........ooo.....","................","................"},
 {"ohjhjhjhjhjhsjo.","ohjhjhjhjhjhdo..","ojojojojojojo...",".o.o.o.o.o.o....","................","................","................"},
 {".ohjhjhjhjhjhjo.","ohjhjhjhjhjhjhjo","ojojojojojojojo.",".o.o.o.o.o.o.o..","................","................","................"},
},
{ // long curls
 {"ohhjsessssesjhjo",".ojhssssssssjho.","ohhjjssssddjhhjo","ojhjoossddoojhjo",".ojjo.oooo.ojjo.","..oo........oo..","................"},
 {"ohhjhjsessseso..",".ojhhjssssssso..","ohhjhjjssssso...","ojjhjjodssso....",".ojjjo.oooo.....","..ooo...........","................"},
 {"ohhjhhjjsssesso.",".ojhhjhjssssso..","ohhjhhjjssddo...","ojjhjjjodsso....",".ojjjjo.oooo....","..oooo..........","................"},
 {"ohhjhhjhhjhhjso.",".ojhhjhhjhhjhso.","ohhjhhjhhjhhjo..","ojjhjhhjhhjjjo..",".ojjjhjjhjjjo...","..oooooooooo....","................"},
 {"ohhjhhjhhjhhjhjo",".ojhhjhhjhhjhho.","ohhjhhjhhjhhjhjo","ojjhjhhjhhjhjjjo",".ojjjhjjhjjhjjo.","..oooooooooooo..","................"},
},
};
constexpr int sway_of(int style) { return style == HS_MEDIUM || style == HS_CURTAIN ? 0 : (style == HS_LONG ? 1 : (style == HS_DREADS ? 2 : (style == HS_LONGCURL ? 3 : -1))); }

// Where a beard grows, on skin only: J jaw and sideburns, M moustache, C chin, L lips. From row 11 to row 14.
inline constexpr const char* kBeardZones[kHeadViews][4] = {
 {"...J........J...","...JJ.MMMM.JJ...","....JJCLLCJJ....",".....JCCCCJ....."},
 {".....J..........",".....JJ.MMMM....",".....JJJCLLC....",".....JJCCCC....."},
 {".......J........",".......JJ..MM...",".......JJJCL....","......JJCCC....."},
 {"................","...........J....","...........J....",".........JJ....."},
 {"................","................","................","................"},
};
// A long beard, rows 14 to 17: C and c the beard, o its outline.
inline constexpr const char* kLongBeard[kHeadViews][4] = {
 {"....oCCCCcco....",".....oCCCco.....","......oooo......","................"},
 {"....ocCCCCco....","......oCCCo.....",".......ooo......","................"},
 {"....ojccCCCCo...","......oocCCo....","........ooo.....","................"},
 {"................","................","................","................"},
 {"................","................","................","................"},
};
// clang-format on

// A typo in the art must not survive compilation: every cell is exactly 16x18
// and uses only the documented letters.
constexpr bool art_is(const char* row, const char* letters) {
    int n = 0;
    for (; row[n] != '\0'; ++n) {
        bool known = false;
        for (const char* k = letters; *k; ++k) known = known || row[n] == *k;
        if (!known) return false;
    }
    return n == kHeadW;
}
constexpr bool heads_are_well_formed() {
    for (const auto& style : kHeadArt)
        for (const auto& view : style)
            for (const char* row : view) if (!art_is(row, ".oSsdHhjgfeb")) return false;
    for (const auto& cut : kSwayArt) for (const auto& view : cut) for (const char* row : view) if (!art_is(row, ".oSsdHhjgfeb")) return false;
    for (const auto& view : kBeardZones) for (const char* row : view) if (!art_is(row, ".JMCL")) return false;
    for (const auto& view : kLongBeard) for (const char* row : view) if (!art_is(row, ".oCcj")) return false;
    return true;
}
static_assert(heads_are_well_formed(), "a row of the heads has the wrong length or an unknown letter");

inline uint8_t head_slot(char c) {
    switch (c) {
        case 'o': return IX_OUTLINE;
        case 'S': return IX_SKIN_L;
        case 's': return IX_SKIN;
        case 'd': return IX_SKIN_D;
        case 'H': return IX_HAIR_L;
        case 'h': return IX_HAIR;
        case 'j': return IX_HAIR_D;
        case 'g': return IX_FADE_L;
        case 'f': return IX_FADE;
        case 'e': return IX_EYE;
        case 'b': return IX_BAND;
        case 'C': return IX_CHIN;
        case 'c': return IX_CHIN_D;
        default:  return IX_NONE;
    }
}
// Skin inside a beard zone gets the slot of that zone, in the same tone.
inline uint8_t bearded(uint8_t skin, char zone) {
    const bool dark = skin == IX_SKIN_D;
    if (skin != IX_SKIN && skin != IX_SKIN_L && !dark) return skin;
    switch (zone) {
        case 'J': return dark ? IX_JAW_D : IX_JAW;
        case 'M': return dark ? IX_LIP_D : IX_LIP;
        case 'C': return dark ? IX_CHIN_D : IX_CHIN;
        case 'L': return dark ? IX_MOUTH_D : IX_MOUTH;
        default:  return skin;
    }
}

// Direction 0 looks right, then clockwise as seen on screen: 1 down-right, 2 down
// (toward the camera), 3 down-left, 4 left, 5 up-left, 6 up (away), 7 up-right.
inline constexpr int kBandRow = 8; // across the forehead, just under the hairline
inline Image8 make_head(int style, int dir, bool long_beard = false, bool band = false, bool sway = false) {
    static constexpr int kView[8] = { 2, 1, 0, 1, 2, 3, 4, 3 };
    const int            view     = kView[dir & 7];
    const bool           left     = dir == 3 || dir == 4 || dir == 5;
    const auto&          art      = kHeadArt[clampv(style, 0, HS_COUNT - 1)][view];
    const int            flying   = sway ? sway_of(clampv(style, 0, HS_COUNT - 1)) : -1;
    Image8               img(kHeadW, kHeadH);
    for (int y = 0; y < kHeadH; ++y)
        for (int x = 0; x < kHeadW; ++x) {
            uint8_t v = head_slot(flying >= 0 && y >= kSwayFrom ? kSwayArt[flying][view][y - kSwayFrom][x] : art[y][x]);
            if (band && y == kBandRow && x >= 3 && x <= 12 && v != IX_NONE && v != IX_OUTLINE) v = IX_BAND; // what hangs down at the sides falls over it
            if (y >= 11 && y < 15) v = bearded(v, kBeardZones[view][y - 11][x]);
            if (long_beard && y >= 14 && kLongBeard[view][y - 14][x] != '.') v = head_slot(kLongBeard[view][y - 14][x]);
            img.set(x, y, v);
        }
    if (!left) return img;
    // Mirror the shape but keep the light coming from the upper left.
    Image8 m = img.mirrored();
    static constexpr uint8_t kLit[3][2] = { { IX_HAIR_L, IX_HAIR }, { IX_SKIN_L, IX_SKIN }, { IX_FADE_L, IX_FADE } };
    for (int y = 0; y < kHeadH; ++y)
        for (int x = 0; x < kHeadW; ++x)
            for (const auto& l : kLit) if (m.get(x, y) == l[0]) m.set(x, y, l[1]);
    for (int y = 0; y < kHeadH; ++y)
        for (int x = 0; x < kHeadW; ++x)
            for (const auto& l : kLit) if (img.get(x, y) == l[0] && m.get(x, y) == l[1]) m.set(x, y, l[0]);
    return m;
}

} // namespace px
