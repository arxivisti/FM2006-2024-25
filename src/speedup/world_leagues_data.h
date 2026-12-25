#pragma once
// Auto-generated from db_2024/world_leagues_manifest.json by gen_world_leagues_header.py
#include <stdint.h>

struct WorldLeagueEntry {
    uint32_t nat_uid;
    uint32_t d1_uid;
    uint32_t d2_uid;
    uint32_t cup_uid;
    uint8_t  cont_rid;   // 0=AF, 1=AS, 2=EU, 3=NA, 4=OC, 5=SA
    uint8_t  d1_cnt;     // Active D1 clubs
    uint8_t  d2_cnt;     // Active D2 clubs (0 if no D2)
    uint8_t  cup_size;   // 0, 4, 8, or 16
    uint8_t  d1_meets;   // 2 or 4 round-robin meetings in D1
    uint8_t  d2_meets;   // 2 or 4 round-robin meetings in D2
    uint8_t  releg_cnt;  // 0 if no D2, else 1 or 2
    uint8_t  is_stock;   // 1 if stock FM2006 country
};

static constexpr uint32_t WORLD_LEAGUE_COUNT = 206u;

static const WorldLeagueEntry g_world_leagues[WORLD_LEAGUE_COUNT] = {
    {         38u,   12016011u, 1900254981u,   12016048u, 0u, 20u, 18u, 16u, 2u, 2u, 2u, 0u }, // Nigeria
    {         16u,   12015393u,          0u,   12015446u, 0u, 18u,  0u, 16u, 2u, 0u, 0u, 0u }, // Egypt
    {         25u,   13211639u,          0u,   13211640u, 0u, 18u,  0u, 16u, 2u, 0u, 0u, 0u }, // Kenya
    {         54u,   13135082u,          0u,   13135368u, 0u, 18u,  0u, 16u, 2u, 0u, 0u, 0u }, // Zambia
    {          7u,   12094965u,          0u,   13211625u, 0u, 16u,  0u, 16u, 2u, 0u, 0u, 0u }, // Benin
    {          9u,   13211662u,   12087550u,   12086048u, 0u, 16u, 13u, 16u, 2u, 2u, 2u, 0u }, // Burkina Faso
    {         12u,   13212479u,          0u,   13211669u, 0u, 16u,  0u, 16u, 2u, 0u, 0u, 0u }, // Cape Verde Islands
    {         20u,   13211633u,          0u,   13211634u, 0u, 16u,  0u, 16u, 2u, 0u, 0u, 0u }, // The Gambia
    {         24u,   13109926u,          0u,   12082362u, 0u, 16u,  0u, 16u, 2u, 0u, 0u, 0u }, // Ivory Coast
    {         29u,   13211649u,          0u,   13211650u, 0u, 16u,  0u, 16u, 2u, 0u, 0u, 0u }, // Madagascar
    {         34u,   12019395u,          0u,   12019393u, 0u, 16u,  0u, 16u, 2u, 0u, 0u, 0u }, // Morocco
    {         45u,     131234u,     131235u,     136516u, 0u, 16u, 15u, 16u, 2u, 2u, 2u, 1u }, // South Africa
    {     918740u, 1970000027u, 1900003885u, 1970000028u, 0u, 16u, 12u, 16u, 2u, 2u, 2u, 0u }, // Mayotte
    {         21u,   13109924u,          0u,   13109929u, 0u, 15u,  0u,  8u, 2u, 0u, 0u, 0u }, // Ghana
    {         48u,   13211724u,          0u,   13211725u, 0u, 15u,  0u,  8u, 2u, 0u, 0u, 0u }, // Tanzania
    {          5u,   12015290u, 1900021476u,   12015344u, 0u, 14u, 18u, 16u, 2u, 2u, 2u, 0u }, // Algeria
    {          6u,   12034515u,          0u,   12034548u, 0u, 14u,  0u,  8u, 2u, 0u, 0u, 0u }, // Angola
    {         41u,   13191657u,   12078428u,   12093151u, 0u, 14u, 18u, 16u, 2u, 2u, 2u, 0u }, // Senegal
    {         50u,   13211727u,   12094290u,   12094157u, 0u, 14u, 10u, 16u, 2u, 2u, 2u, 0u }, // Togo
    {         51u,   12019164u,          0u,   12019218u, 0u, 14u,  0u,  8u, 2u, 0u, 0u, 0u }, // Tunisia
    {         18u,   13211690u,          0u,   13211691u, 0u, 13u,  0u,  8u, 2u, 0u, 0u, 0u }, // Ethiopia
    {         23u,   13211628u,          0u,   13211656u, 0u, 12u,  0u,  8u, 2u, 0u, 0u, 0u }, // Guinea-Bissau
    {     917510u, 1970000025u,          0u, 1970000026u, 0u, 12u,  0u,  8u, 2u, 0u, 0u, 0u }, // Réunion
    {         10u,   13211665u,          0u,   13211666u, 0u, 11u,  0u,  8u, 2u, 0u, 0u, 0u }, // Burundi
    {         22u,   13211636u,          0u,   13211637u, 0u, 11u,  0u,  8u, 2u, 0u, 0u, 0u }, // Guinea
    {         31u,   13162593u,          0u,   12076263u, 0u, 11u,  0u,  8u, 2u, 0u, 0u, 0u }, // Mali
    {         37u,   13211700u,          0u,   13211701u, 0u, 11u,  0u,  8u, 2u, 0u, 0u, 0u }, // Niger
    {         43u,   13211712u,          0u,   13211713u, 0u, 11u,  0u,  8u, 2u, 0u, 0u, 0u }, // Sierra Leone
    {         46u,   36513629u,          0u,   36513630u, 0u, 11u,  0u,  8u, 2u, 0u, 0u, 0u }, // Sudan
    {         11u,   13172336u,   13172337u,   13172338u, 0u, 10u, 13u, 16u, 2u, 2u, 2u, 0u }, // Cameroon
    {         28u,   13208974u,          0u,   13209031u, 0u, 10u,  0u,  8u, 2u, 0u, 0u, 0u }, // Libya
    {         32u,   13211655u,          0u,   13211692u, 0u, 10u,  0u,  8u, 2u, 0u, 0u, 0u }, // Mauritania
    {         36u,   13211697u,          0u,   13211698u, 0u, 10u,  0u,  8u, 2u, 0u, 0u, 0u }, // Namibia
    {         49u,   13191378u,          0u,   13191380u, 0u, 10u,  0u,  8u, 2u, 0u, 0u, 0u }, // Congo
    {         52u,   39037297u,          0u,   13217110u, 0u, 10u,  0u,  8u, 2u, 0u, 0u, 0u }, // Uganda
    {         40u,   13214091u,          0u,   13211707u, 0u,  9u,  0u,  8u, 4u, 0u, 0u, 0u }, // São Tomé and Príncipe
    {         42u,   13211709u,          0u,   13211710u, 0u,  9u,  0u,  8u, 4u, 0u, 0u, 0u }, // Seychelles
    {          8u,   13211659u,          0u,   13211660u, 0u,  8u,  0u,  8u, 4u, 0u, 0u, 0u }, // Botswana
    {         14u,   13211674u,          0u,   13211675u, 0u,  8u,  0u,  8u, 4u, 0u, 0u, 0u }, // Chad
    {         27u,   13170555u,          0u,   13170557u, 0u,  8u,  0u,  8u, 4u, 0u, 0u, 0u }, // Liberia
    {         33u,   13211694u,          0u,   13211695u, 0u,  8u,  0u,  8u, 4u, 0u, 0u, 0u }, // Mauritius
    {         44u,   13211715u,          0u,   13211716u, 0u,  8u,  0u,  8u, 4u, 0u, 0u, 0u }, // Somalia
    {         55u,   13190228u,          0u,   13190230u, 0u,  8u,  0u,  8u, 4u, 0u, 0u, 0u }, // Zimbabwe
    {     129511u,   13211687u,          0u,   13211688u, 0u,  8u,  0u,  8u, 4u, 0u, 0u, 0u }, // Eritrea
    {         13u,   13211671u,          0u,   13211672u, 0u,  7u,  0u,  4u, 4u, 0u, 0u, 0u }, // Central African Republic
    {         26u,   13211643u,          0u,   13211644u, 0u,  7u,  0u,  4u, 4u, 0u, 0u, 0u }, // Lesotho
    {         35u,   13191166u,          0u,   13193812u, 0u,  7u,  0u,  4u, 4u, 0u, 0u, 0u }, // Mozambique
    {         39u,   13211703u,          0u,   13211704u, 0u,  7u,  0u,  4u, 4u, 0u, 0u, 0u }, // Rwanda
    {         47u,   13211721u,          0u,   13211722u, 0u,  7u,  0u,  4u, 4u, 0u, 0u, 0u }, // Eswatini
    {         15u,   13211677u,          0u,   13211678u, 0u,  6u,  0u,  4u, 4u, 0u, 0u, 0u }, // Djibouti
    {         17u,   13221306u,          0u,   13211685u, 0u,  6u,  0u,  4u, 4u, 0u, 0u, 0u }, // Equatorial Guinea
    {         19u,   13211630u,          0u,   13211631u, 0u,  6u,  0u,  4u, 4u, 0u, 0u, 0u }, // Gabon
    {         30u,   13211652u,          0u,   13211653u, 0u,  6u,  0u,  4u, 4u, 0u, 0u, 0u }, // Malawi
    {         53u, 1900278441u,          0u,   13211682u, 0u,  6u,  0u,  4u, 4u, 0u, 0u, 0u }, // Democratic Republic of Congo
    {     919586u, 1900120721u,          0u, 1900120725u, 0u,  6u,  0u,  4u, 4u, 0u, 0u, 0u }, // Comoros
    {        116u,     102428u,     115424u,     102429u, 1u, 18u, 12u, 16u, 2u, 2u, 2u, 0u }, // Japan (routed via world_leagues_mod; stock jpn_setup_comps @ 0x4A9D00 is empty ret stub)
    {        114u,    1018789u,    1018790u,   23087352u, 1u, 16u, 18u, 16u, 2u, 2u, 2u, 0u }, // Iran
    {        131u,    5630004u,          0u,    5629858u, 1u, 16u,  0u, 16u, 2u, 0u, 0u, 0u }, // Pakistan
    {        136u,    5633774u,          0u,    5633779u, 1u, 16u,  0u, 16u, 2u, 0u, 0u, 0u }, // Sri Lanka
    {        141u,   23390834u,          0u,   23276339u, 1u, 16u,  0u, 16u, 2u, 0u, 0u, 0u }, // Philippines
    {        110u,     130931u,     131126u,     130933u, 1u, 14u, 13u, 16u, 2u, 2u, 2u, 1u }, // China PR
    {        113u,    5385746u,    7744910u,    7746536u, 1u, 14u, 10u, 16u, 2u, 2u, 2u, 1u }, // Indonesia
    {        135u,     136407u,    5707678u,     136408u, 1u, 14u, 11u, 16u, 2u, 2u, 2u, 1u }, // South Korea
    {        137u,    5635022u,          0u,    5635115u, 1u, 14u,  0u,  8u, 2u, 0u, 0u, 0u }, // Syria
    {        143u,    7880000u,    7880028u,    7880029u, 1u, 14u, 14u, 16u, 2u, 2u, 2u, 0u }, // United Arab Emirates
    {        144u,    7900421u,    7900422u,    7900423u, 1u, 14u,  9u, 16u, 2u, 4u, 1u, 0u }, // Uzbekistan
    {        145u,    8550000u,    8550001u,    8550003u, 1u, 14u, 14u, 16u, 2u, 2u, 2u, 0u }, // Vietnam
    {        115u,   23038303u,          0u,   23090999u, 1u, 12u,  0u,  8u, 2u, 0u, 0u, 0u }, // Iraq
    {        133u,    7920263u,    7920264u,    5634751u, 1u, 12u, 14u, 16u, 2u, 2u, 2u, 0u }, // Saudi Arabia
    {        140u,    1014134u,    1039608u,    7460103u, 1u, 12u,  8u, 16u, 2u, 4u, 1u, 0u }, // Thailand
    {       1662u,   23091052u, 1900027925u,   23191793u, 1u, 12u, 18u, 16u, 2u, 2u, 2u, 0u }, // Palestine
    {        122u,    5634246u,          0u,   23103790u, 1u, 11u,  0u,  8u, 2u, 0u, 0u, 0u }, // Laos
    {        123u,    5629952u,    5631613u,    5629966u, 1u, 11u, 16u, 16u, 2u, 2u, 2u, 0u }, // Lebanon
    {        127u,   23090922u,          0u,   23193569u, 1u, 11u,  0u,  8u, 2u, 0u, 0u, 0u }, // Myanmar
    {        130u,   23071760u,          0u,   22014729u, 1u, 11u,  0u,  8u, 2u, 0u, 0u, 0u }, // Oman
    {        107u,    1039313u,    1039314u,   23085565u, 1u, 10u,  8u, 16u, 2u, 4u, 1u, 0u }, // Bahrain
    {        108u,    5630062u,          0u,    5630061u, 1u, 10u,  0u,  8u, 2u, 0u, 0u, 0u }, // Bangladesh
    {        109u,    5630275u,          0u,   23086528u, 1u, 10u,  0u,  8u, 2u, 0u, 0u, 0u }, // Brunei Darussalam
    {        112u,    5624525u,    7640505u,    5624532u, 1u, 10u, 12u, 16u, 2u, 2u, 2u, 1u }, // India
    {        117u,    5635278u,    5635282u,    5635281u, 1u, 10u, 12u, 16u, 2u, 2u, 2u, 0u }, // Jordan
    {        132u,    5632126u,    5632158u,    5632159u, 1u, 10u,  6u, 16u, 2u, 4u, 1u, 0u }, // Qatar
    {        134u,    5395850u,    7801114u,    1004911u, 1u, 10u, 10u, 16u, 2u, 2u, 2u, 1u }, // Singapore
    {        138u,   23397138u,          0u,   23163229u, 1u, 10u,  0u,  8u, 2u, 0u, 0u, 0u }, // Chinese Taipei (China PR)
    {        139u,   59007964u,          0u,   59007966u, 1u, 10u,  0u,  8u, 2u, 0u, 0u, 0u }, // Tajikistan
    {        142u,    5638083u,          0u,    5638097u, 1u,  9u,  0u,  8u, 4u, 0u, 0u, 0u }, // Turkmenistan
    {        146u,   23090900u,          0u,   23090902u, 1u,  9u,  0u,  8u, 4u, 0u, 0u, 0u }, // Yemen
    {    5626837u,   23396186u,          0u,   23396220u, 1u,  9u,  0u,  8u, 4u, 0u, 0u, 0u }, // East Timor
    {        111u,    5624449u,    5624450u,     147062u, 1u,  8u, 13u, 16u, 4u, 2u, 1u, 1u }, // Hong Kong (China PR)
    {        118u,   23084471u,          0u,   23098891u, 1u,  8u,  0u,  8u, 4u, 0u, 0u, 0u }, // Cambodia
    {        124u,    5630248u,    5630268u,   23078223u, 1u,  8u,  9u, 16u, 4u, 4u, 1u, 0u }, // Macau (China PR)
    {        125u,    5624536u,    1002136u,    1016197u, 1u,  8u,  8u, 16u, 4u, 4u, 1u, 1u }, // Malaysia
    {        126u,    5637985u,    5638034u,    5638008u, 1u,  8u, 10u, 16u, 4u, 2u, 1u, 0u }, // Maldives
    {     131012u,   23210915u,          0u, 1970000019u, 1u,  8u,  0u,  8u, 4u, 0u, 0u, 0u }, // Bhutan
    {        121u,   59005735u,          0u,   59005737u, 1u,  7u,  0u,  4u, 4u, 0u, 0u, 0u }, // Kyrgyzstan
    {        129u,   23100525u,          0u,   23160187u, 1u,  7u,  0u,  4u, 4u, 0u, 0u, 0u }, // North Korea
    {     129508u,    5632916u,          0u,   23226177u, 1u,  7u,  0u,  4u, 4u, 0u, 0u, 0u }, // Guam
    {        128u, 1900089622u,          0u,   23162928u, 1u,  6u,  0u,  4u, 4u, 0u, 0u, 0u }, // Nepal
    {     129505u,   23090971u,          0u,   23194436u, 1u,  6u,  0u,  4u, 4u, 0u, 0u, 0u }, // Mongolia
    {        765u,         11u,         12u,    1301426u, 2u, 20u, 24u, 16u, 2u, 2u, 2u, 1u }, // England
    {        769u,         16u,         17u,     109288u, 2u, 20u, 20u, 16u, 2u, 2u, 2u, 1u }, // France
    {        776u,         32u,         33u,    1301412u, 2u, 20u, 22u, 16u, 2u, 2u, 2u, 1u }, // Italy
    {        796u,         67u,         68u,    1301422u, 2u, 20u, 22u, 16u, 2u, 2u, 2u, 1u }, // Spain
    {        757u,          1u,          2u,    1301404u, 2u, 18u, 18u, 16u, 2u, 2u, 2u, 1u }, // Belgium
    {        771u,         22u,         23u,    1301410u, 2u, 18u, 18u, 16u, 2u, 2u, 2u, 1u }, // Germany
    {        784u,         29u,         30u,     120861u, 2u, 18u, 20u, 16u, 2u, 2u, 2u, 1u }, // Netherlands
    {        788u,         60u,         61u,    1301421u, 2u, 18u, 18u, 16u, 2u, 2u, 2u, 1u }, // Portugal
    {        799u,     130286u,     463479u,     130284u, 2u, 18u, 18u, 16u, 2u, 2u, 2u, 1u }, // Türkiye
    {        801u,     130672u,     353063u,     130671u, 2u, 18u, 18u, 16u, 2u, 2u, 2u, 1u }, // Wales
    {        759u,    8401073u,    8407360u,   95003534u, 2u, 16u, 16u, 16u, 2u, 2u, 2u, 0u }, // Bosnia and Herzegovina
    {        763u,     131287u,     131288u,     136040u, 2u, 16u, 16u, 16u, 2u, 2u, 2u, 1u }, // Czechia
    {        772u,     129650u,     129651u,     129649u, 2u, 16u, 16u, 16u, 2u, 2u, 2u, 1u }, // Greece
    {        773u,    7520391u,    7520393u,    7520395u, 2u, 16u, 16u, 16u, 2u, 2u, 2u, 1u }, // Hungary
    {        785u,     130023u,     130024u,     130025u, 2u, 16u, 12u, 16u, 2u, 2u, 2u, 1u }, // Northern Ireland
    {        787u,     129558u,     129559u,     129562u, 2u, 16u, 18u, 16u, 2u, 2u, 2u, 1u }, // Poland
    {        790u,    7540024u,    7540080u,     150913u, 2u, 16u, 16u, 16u, 2u, 2u, 2u, 1u }, // Romania
    {        791u,     130486u,     130487u,     130694u, 2u, 16u, 18u, 16u, 2u, 2u, 2u, 1u }, // Russia
    {        800u,    5314301u,    5314302u,    5314307u, 2u, 16u, 18u, 16u, 2u, 2u, 2u, 1u }, // Ukraine
    {        802u,     132321u,    5776050u,     136499u, 2u, 16u, 16u, 16u, 2u, 2u, 2u, 1u }, // Serbia (SuperLiga 16 + Prva liga Srbija 16; former MNE group 5745020 removed)
    {        760u,    7500000u,    7509144u,    7500078u, 2u, 15u, 14u, 16u, 2u, 2u, 2u, 1u }, // Bulgaria
    {        119u,   59007527u,   59010820u,   59007598u, 2u, 14u, 11u, 16u, 2u, 2u, 2u, 0u }, // Kazakhstan
    {        758u,    7483354u,    7483366u,    7483372u, 2u, 14u, 16u, 16u, 2u, 2u, 2u, 1u }, // Belarus
    {        762u,     692430u,     692431u,   26014948u, 2u, 14u, 14u, 16u, 2u, 2u, 2u, 0u }, // Cyprus
    {        768u,     129120u,     129131u,     129119u, 2u, 14u, 14u, 16u, 2u, 2u, 2u, 1u }, // Finland
    {        786u,    1300397u,    1300398u,    1301419u, 2u, 14u, 16u, 16u, 2u, 2u, 2u, 1u }, // Norway
    {        797u,         50u,         52u,     145431u, 2u, 14u, 16u, 16u, 2u, 2u, 2u, 1u }, // Sweden
    {        761u,     129645u,     129987u,     149250u, 2u, 12u, 12u, 16u, 2u, 2u, 2u, 1u }, // Croatia
    {        764u,          6u,          7u,     150915u, 2u, 12u, 16u, 16u, 2u, 2u, 2u, 1u }, // Denmark
    {        775u,    7860000u,    7860001u,    7860002u, 2u, 12u, 12u, 16u, 2u, 2u, 2u, 1u }, // Israel
    {        780u,    5340000u,    5340022u,    5340010u, 2u, 12u, 13u, 16u, 2u, 2u, 2u, 0u }, // Luxembourg
    {        781u,    8401070u,    8401071u,   47020292u, 2u, 12u,  8u, 16u, 2u, 4u, 1u, 0u }, // North Macedonia
    {        789u,     129372u,     129373u,     129374u, 2u, 12u, 10u, 16u, 2u, 2u, 2u, 1u }, // Republic of Ireland
    {        793u,         45u,         46u,    1301430u, 2u, 12u, 10u, 16u, 2u, 2u, 2u, 1u }, // Scotland
    {   68002129u,   36532636u,          0u,   36500071u, 2u, 11u,  0u,  8u, 2u, 0u, 0u, 0u }, // Gibraltar
    {        752u,    8350942u,    8351372u,    8351374u, 2u, 10u, 12u, 16u, 2u, 2u, 2u, 0u }, // Albania
    {        754u,   59006196u,          0u,   59006199u, 2u, 10u,  0u,  8u, 2u, 0u, 0u, 0u }, // Armenia
    {        755u,     136543u,     136544u,     136547u, 2u, 10u, 10u, 16u, 2u, 2u, 2u, 1u }, // Austria
    {        756u,   59006943u,          0u,   59007606u, 2u, 10u,  0u,  8u, 2u, 0u, 0u, 0u }, // Azerbaijan
    {        766u,    7681558u,    7681559u,    7681867u, 2u, 10u, 10u, 16u, 2u, 2u, 2u, 0u }, // Estonia
    {        767u,    8300358u,    8300362u,    8300390u, 2u, 10u,  6u, 16u, 2u, 4u, 1u, 0u }, // Faroe Islands
    {        770u,   59126495u,   59126496u,   59007870u, 2u, 10u, 18u, 16u, 2u, 2u, 2u, 0u }, // Georgia
    {        774u,    7840132u,    7840133u,    7840167u, 2u, 10u, 10u, 16u, 2u, 2u, 2u, 1u }, // Iceland
    {        779u,    2300046u,    2300047u,   47017546u, 2u, 10u, 12u, 16u, 2u, 2u, 2u, 0u }, // Lithuania
    {        782u,    2300050u,    2300051u, 1970000015u, 2u, 10u, 10u, 16u, 2u, 2u, 2u, 0u }, // Malta
    {        794u,    7560276u,    7560277u,    7560279u, 2u, 10u, 16u, 16u, 2u, 2u, 2u, 1u }, // Slovakia
    {        795u,    7580000u,    7580001u,    7580014u, 2u, 10u, 10u, 16u, 2u, 2u, 2u, 1u }, // Slovenia
    {        798u,     137889u,     137890u,     137892u, 2u, 10u, 18u, 16u, 2u, 2u, 2u, 1u }, // Switzerland
    {   68002127u, 1970000029u,   62002147u, 1970000030u, 2u, 10u, 10u, 16u, 2u, 2u, 2u, 0u }, // Montenegro
    {   68002128u,   89056580u,   89056582u,   89056583u, 2u, 10u, 16u, 16u, 2u, 2u, 2u, 0u }, // Kosovo
    {        753u,   47000005u,          0u,   67065287u, 2u,  8u,  0u,  8u, 4u, 0u, 0u, 0u }, // Andorra
    {        777u,    8403697u,    8403699u,   47017525u, 2u,  8u, 12u, 16u, 4u, 2u, 1u, 0u }, // Latvia
    {        783u,   59007607u,          0u,   59007608u, 2u,  8u,  0u,  8u, 4u, 0u, 0u, 0u }, // Moldova
    {        778u,          0u,          0u,          0u, 2u,  0u,  0u,  0u, 4u, 0u, 0u, 1u }, // Liechtenstein
    {        379u,     135973u,     135974u,     135977u, 3u, 18u, 20u, 16u, 2u, 2u, 2u, 1u }, // Mexico
    {     917496u,   82062411u,          0u, 1970000021u, 3u, 16u,  0u, 16u, 2u, 0u, 0u, 0u }, // French Guiana
    {        377u,   81001093u,   81061266u,   81010065u, 3u, 14u, 18u, 16u, 2u, 2u, 2u, 0u }, // Jamaica
    {        359u,   20017552u,          0u,   20017553u, 3u, 13u,  0u,  8u, 2u, 0u, 0u, 0u }, // Antigua and Barbuda
    {     917502u,   82062798u,          0u, 1970000023u, 3u, 13u,  0u,  8u, 2u, 0u, 0u, 0u }, // Martinique
    {        366u,   80000563u,          0u, 1970000004u, 3u, 12u,  0u,  8u, 2u, 0u, 0u, 0u }, // Costa Rica
    {        387u,   37040965u,   45082468u, 1970000013u, 3u, 12u, 18u, 16u, 2u, 2u, 2u, 0u }, // Suriname
    {        389u,   82000461u,   82002896u,   45024430u, 3u, 12u, 18u, 16u, 2u, 2u, 2u, 0u }, // Trinidad and Tobago
    {        390u,         40u,         42u,     109134u, 3u, 12u, 12u, 16u, 2u, 2u, 2u, 1u }, // United States
    {     917498u,   82062570u,          0u, 1970000022u, 3u, 12u,  0u,  8u, 2u, 0u, 0u, 0u }, // Guadeloupe
    {        361u,   82061861u,   82062118u, 1970000001u, 3u, 11u, 14u, 16u, 2u, 2u, 2u, 0u }, // Barbados
    {        382u,   86000021u,          0u, 1970000009u, 3u, 11u,  0u,  8u, 2u, 0u, 0u, 0u }, // Panama
    {        360u,   82061993u,          0u, 1970000000u, 3u, 10u,  0u,  8u, 2u, 0u, 0u, 0u }, // Aruba
    {        380u,   45082480u,          0u, 1970000008u, 3u, 10u,  0u,  8u, 2u, 0u, 0u, 0u }, // Curaçao
    {        388u,   73100008u,          0u, 1970000014u, 3u, 10u,  0u,  8u, 2u, 0u, 0u, 0u }, // The Bahamas
    {        368u,   45082481u,          0u,   82062389u, 3u,  9u,  0u,  8u, 4u, 0u, 0u, 0u }, // Dominica
    {        371u,   82061799u,          0u, 1970000005u, 3u,  9u,  0u,  8u, 4u, 0u, 0u, 0u }, // Grenada
    {        374u,   45082433u,          0u, 1970000006u, 3u,  9u,  0u,  8u, 4u, 0u, 0u, 0u }, // Guyana
    {        375u,   73100020u,          0u, 1970000007u, 3u,  9u,  0u,  8u, 4u, 0u, 0u, 0u }, // Haiti
    {     142527u,   82061057u,          0u, 1970000020u, 3u,  9u,  0u,  8u, 4u, 0u, 0u, 0u }, // Dominican Republic
    {        365u,   45082434u,          0u, 1970000003u, 3u,  8u,  0u,  8u, 4u, 0u, 0u, 0u }, // Cayman Islands
    {        384u,   45082432u,          0u, 1900071466u, 3u,  8u,  0u,  8u, 4u, 0u, 0u, 0u }, // Saint Lucia
    {        385u,   45082430u,          0u, 1970000011u, 3u,  8u,  0u,  8u, 4u, 0u, 0u, 0u }, // Saint Kitts and Nevis
    {        386u,   45082431u,   45082441u, 1970000012u, 3u,  8u, 10u, 16u, 4u, 2u, 1u, 0u }, // Saint Vincent and the Grenadines
    {     129517u,   82062234u,          0u, 1970000017u, 3u,  8u,  0u,  8u, 4u, 0u, 0u, 0u }, // British Virgin Islands
    {     917506u,   82063130u,          0u,   82079663u, 3u,  7u,  0u,  4u, 4u, 0u, 0u, 0u }, // Sint Maarten
    {        362u,   87001465u,          0u, 1970000002u, 3u,  6u,  0u,  4u, 4u, 0u, 0u, 0u }, // Belize
    {        364u,    1900171u,          0u,    1900173u, 3u,  6u,  0u,  4u, 4u, 0u, 0u, 0u }, // Canada
    {        373u,   87000495u,          0u,   87017648u, 3u,  6u,  0u,  4u, 4u, 0u, 0u, 0u }, // Guatemala
    {        383u,   82076123u,          0u, 1970000010u, 3u,  6u,  0u,  4u, 4u, 0u, 0u, 0u }, // Puerto Rico
    {     129523u,   82079249u,          0u, 1970000018u, 3u,  6u,  0u,  4u, 4u, 0u, 0u, 0u }, // US Virgin Islands
    {     917508u,   82063041u,          0u, 1970000024u, 3u,  6u,  0u,  4u, 4u, 0u, 0u, 0u }, // Saint Martin
    {     129532u,    8457145u,          0u,   23209369u, 4u, 14u,  0u,  8u, 2u, 0u, 0u, 0u }, // New Caledonia
    {       1439u,    8459343u,          0u,   23209370u, 4u, 12u,  0u,  8u, 2u, 0u, 0u, 0u }, // Papua New Guinea
    {       1440u,    8457146u,          0u,   23209373u, 4u, 12u,  0u,  8u, 2u, 0u, 0u, 0u }, // Solomon Islands
    {       1441u,    8457147u,          0u,   23209358u, 4u, 12u,  0u,  8u, 2u, 0u, 0u, 0u }, // Tahiti
    {       1443u,    8459267u,          0u,   23211678u, 4u, 12u,  0u,  8u, 2u, 0u, 0u, 0u }, // Vanuatu
    {       1437u,    8457149u,          0u,   23209364u, 4u, 11u,  0u,  8u, 2u, 0u, 0u, 0u }, // Fiji
    {       1444u,    8457148u,          0u,   23210847u, 4u, 10u,  0u,  8u, 2u, 0u, 0u, 0u }, // Samoa
    {     129504u,    8459333u,          0u,   23209397u, 4u, 10u,  0u,  8u, 2u, 0u, 0u, 0u }, // American Samoa
    {       1435u,     129985u,     130185u,     149558u, 4u,  8u, 15u, 16u, 4u, 2u, 1u, 1u }, // Australia
    {       1438u,     432262u,          0u, 1808454928u, 4u,  8u,  0u,  8u, 4u, 0u, 0u, 0u }, // New Zealand
    {       1442u,    8459277u,          0u,   23209376u, 4u,  8u,  0u,  8u, 4u, 0u, 0u, 0u }, // Tonga
    {       1436u,    8459307u,          0u, 1970000016u, 4u,  7u,  0u,  4u, 4u, 0u, 0u, 0u }, // Cook Islands
    {       1649u,     102421u,     102422u, 1800000074u, 5u, 20u, 20u, 16u, 2u, 2u, 2u, 1u }, // Argentina
    {       1651u,     102423u,     107191u,     102427u, 5u, 20u, 20u, 16u, 2u, 2u, 2u, 1u }, // Brazil
    {       1652u,    5250792u,    5250793u,    5251645u, 5u, 20u, 14u, 16u, 2u, 2u, 2u, 1u }, // Chile
    {       1653u,    5260948u,    5260950u, 1800000076u, 5u, 18u, 18u, 16u, 2u, 2u, 2u, 1u }, // Colombia
    {       1657u,    5512770u,    5512771u,    8826789u, 5u, 18u, 15u, 16u, 2u, 2u, 2u, 1u }, // Uruguay
    {       1654u,   80000566u,   80000567u, 1900015109u, 5u, 16u, 18u, 16u, 2u, 2u, 2u, 0u }, // Ecuador
    {       1650u,   86000000u,          0u,   86019125u, 5u, 14u,  0u,  8u, 2u, 0u, 0u, 0u }, // Bolivia
    {       1656u,    5290551u,    5290553u,    5290552u, 5u, 14u, 13u, 16u, 2u, 2u, 2u, 1u }, // Peru
    {       1658u,   86000001u,   86000002u,   19166135u, 5u, 14u, 11u, 16u, 2u, 2u, 2u, 0u }, // Venezuela
    {       1655u,   79010950u,   79010962u,   79032895u, 5u, 12u, 18u, 16u, 2u, 2u, 2u, 0u }, // Paraguay
};
