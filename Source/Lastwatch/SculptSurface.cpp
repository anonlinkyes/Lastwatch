#include "SculptSurface.h"

namespace Watch::Sculpt
{
namespace Section
{
struct FSlice
{
    double Z, FrontEdge, RearEdge, Width;
    double Lean=0., Curve=.94, Tone=.95;
};
struct FPattern
{
    const FSlice* Knots;
    int Count, Around, Along;
};
template<size_t N>
constexpr FPattern lathe(const FSlice(&Cross)[N],int Sides=28,int Steps=2)
{
    return {Cross,int(N),Sides,Steps};
}

// Orthographic studies, feet or root at the bottom of each list. Front
// and rear are signed +X readings. Width is a half-measure. Changes in
// section exponent pick out the cheek, the heel and the flats of a plate.
FPattern Select(int Kind)
{
    static constexpr FSlice Runner[]={
        {-1,.50,.28,.22,.04,.73,.53},{-.9,.84,.23,.46,.04,.68,.78},
        {-.75,.91,-.24,.49,.025,.79,.82},{-.65,.83,-.66,.56,.02,.86,.66},
        {-.54,.89,-.86,.73,.01,.79,.95},{-.42,.92,-.9,.89,0,.74,1},
        {-.32,.94,-.94,.86,-.03,.85,.76},{-.11,.96,-.97,.89,-.025,.91,.86},
        {.09,1.,-1.,.95,-.018,.83,1},{.15,.97,-1.02,1.,-.01,.9,.97},
        {.31,.93,-1.04,.97,.02,.89},{.58,.77,-.92,.9,.03,.84},
        {.79,.56,-.75,.71,0,.9},{.94,.28,-.5,.48,0,.96},
        {1,.02,-.21,.19,-.03}
    };
    static constexpr FSlice Jaw[]={
        {-1,.88,.23,.31,.05,.71,.61},{-.82,1.,-.21,.61,.06,.8,.92},
        {-.45,.95,-.7,.83,0,.73,.88},{-.12,.93,-.94,.96,0,.75,.82},
        {.33,.82,-1,1,0,.68,.59},{.51,.79,-.96,.93,0,.68,.82},
        {.86,.62,-.71,.76,-.05,.77,.92},{1,.52,-.62,.72,-.05,.8,.51}
    };
    static constexpr FSlice Hood[]={
        {-1,.28,-.2,.46,.08,.84,.43},{-.88,.59,-.56,.68,.08,.83,.7},
        {-.72,.81,-.82,.82,.06,.9,.81},{-.58,.94,-.9,.91,.07,.84,.8},
        {-.35,.97,-.94,.9,.08,.84,.73},{-.22,.99,-.9,.92,.05,.92,.98},
        {-.06,.94,-.93,.98,.04,.86,.85},{.06,1.01,-.96,.92,.03,.84,.74},
        {.28,.93,-.98,.94,0,.81,.92},{.58,.73,-.97,.89,-.05,.87,.87},
        {.75,.47,-.81,.76,-.08,.77,.96},{.92,.27,-.68,.54,-.06,.84,.84},
        {1,-.02,-.43,.27,-.06}
    };
    static constexpr FSlice Pouch[]={
        {-1,.21,-.28,.34,0,.76,.62},{-.94,.5,-.48,.58,-.025,.86,.77},
        {-.83,.66,-.69,.79,-.03,.91,.69},{-.77,.73,-.81,.82,-.04,.95,.73},
        {-.57,.92,-.93,.94,-.06,.92,.94},{-.28,1,-1,1,-.04,.91,.99},
        {-.07,1,-.99,.97,-.03,.94,.95},{.19,.91,-.98,.96,-.01,.88,.94},
        {.56,.69,-.9,.83,.02,.91,.85},{.87,.36,-.67,.66,.02,.84,.75},
        {1,.01,-.42,.45,.035,.96,.71}
    };
    static constexpr FSlice Coat[]={
        {-1,.33,-.84,.82,-.02,.79,.59},{-.94,.43,-.94,.94,-.02,.78,.88},
        {-.88,.57,-.97,.9,0,.75,.66},{-.55,.89,-.91,.95,.035,.73,.89},
        {-.42,.89,-.98,.99,.025,.79,.82},{-.3,.81,-.91,.93,.04,.74,.73},
        {.08,.91,-.93,.96,.01,.78,.91},{.5,.87,-.89,1,0,.72,.93},
        {.67,.68,-.82,.96,-.02,.81,.84},{.8,.39,-.74,.83,0,.85,.89},
        {.92,.02,-.63,.61,-.04,.94,.7},{1,-.14,-.53,.48,-.05,.92,.55}
    };
    static constexpr FSlice Mask[]={
        {-1,.87,.29,.21,0,.64,.48},{-.84,.96,.03,.41,0,.61,.85},
        {-.63,.9,-.41,.53,0,.63,.78},{-.47,.9,-.79,.75,0,.63,.81},
        {-.27,.99,-.86,.94,0,.69,.85},{-.09,.94,-.89,.88,0,.81,.77},
        {.02,.89,-.94,.87,0,.68,.65},{.19,.95,-.96,1,0,.69,1},
        {.34,.74,-.99,.98,0,.78,.88},{.49,.68,-.96,.89,0,.82,.89},
        {.72,.45,-.82,.79,0,.72,.86},{.94,.25,-.6,.45,0,.77,.78},
        {1,.07,-.33,.27,0,.89,.78}
    };
    static constexpr FSlice Mantle[]={
        {-1,.62,-.66,.46,0,.66,.54},{-.88,.79,-.78,.55,0,.68,.73},
        {-.54,.83,-.83,.71,0,.77,.79},{-.19,.96,-.94,.83,0,.71,.74},
        {.07,1,-.97,.96,0,.68,.87},{.18,.94,-1,.97,0,.71,.75},
        {.53,.88,-.91,1,.01,.69,.98},{.65,.73,-.8,.95,.02,.77,.89},
        {.86,.41,-.77,.69,.025,.84,.82},{1,.24,-.56,.5,.03,.78,.59}
    };
    static constexpr FSlice Cap[]={
        {-1,.65,-.84,.86,0,.68,.75},{-.9,.79,-.98,.97,0,.69,.96},
        {-.77,.8,-.99,.99,0,.73,.98},{-.72,.74,-.94,.96,0,.75,.55},
        {-.42,.85,-.89,.96,0,.72,.88},{.13,.96,-.8,.94,0,.81,.96},
        {.42,.85,-.74,.87,0,.81,.97},{.8,.73,-.42,.59,0,.85,.93},
        {1,.38,-.16,.32,0,.81,.92}
    };
    static constexpr FSlice Shoe[]={
        {-1,.94,-.92,.91,0,.72,.5},{-.95,1,-1,.96,0,.76,.89},
        {-.7,.98,-.99,.94,0,.76,.94},{-.64,.95,-.97,.93,0,.77,.67},
        {-.4,.91,-.94,.97,0,.73,.91},{-.13,.78,-.89,.92,0,.73,.97},
        {.11,.28,-.85,.79,0,.78,.82},{.28,.17,-.78,.74,0,.81,.73},
        {.74,.12,-.81,.68,0,.89,.94},{.94,.07,-.81,.64,0,.89,.97},
        {1,.02,-.74,.61,0,.95,.73}
    };
    static constexpr FSlice Mitten[]={
        {-1,.51,-.55,.46,.06,.69,.53},{-.87,.73,-.74,.73,.02,.71,.88},
        {-.72,.91,-1,.95,0,.69,1},{-.54,.99,-.93,1,-.04,.76,.83},
        {-.37,.92,-.83,.93,-.06,.75,.89},{-.07,.85,-.69,.82,-.05,.68,.85},
        {.14,.61,-.59,.66,-.03,.72,.78},{.4,.56,-.66,.72,0,.68,.66},
        {.76,.67,-.77,.81,0,.61,.93},{.89,.68,-.79,.84,0,.66,.95},
        {1,.6,-.69,.77,0,.68,.73}
    };
    static constexpr FSlice Arch[]={
        {-1,.42,-.71,.61,0,.85,.65},{-.93,.64,-.79,.81,0,.83,.97},
        {-.61,1.09,-.49,.98,.02,.87,.86},{-.14,1.45,-.14,.97,.08,.97,.93},
        {.23,1.43,.01,.89,.1,.89,.91},{.58,1.15,-.13,.78,.07,.81,.88},
        {.89,.78,-.54,.76,0,.83,.76},{1,.5,-.51,.59,0,.74,.71}
    };
    static constexpr FSlice Femur[]={
        {-1,.63,-.37,.71,-.15,.87,.68},{-.94,.77,-.75,1.,-.07,.77,.92},
        {-.79,.71,-.86,.87,0,.86,.85},{-.58,.48,-.54,.57,.07,.87,.83},
        {-.23,.55,-.22,.44,.12,.85,.87},{.21,.51,-.21,.41,.03,.85,.93},
        {.65,.42,-.42,.48,-.15,.81,.87},{.81,.55,-.71,.71,-.15,.78,.82},
        {.91,.69,-.77,.84,-.11,.77,.94},{1,.49,-.5,.55,-.07,.86,.75}
    };
    static constexpr FSlice Fang[]={
        {-1,.69,-.86,.77,0,.78,.65},{-.82,.87,-1,.95,.04,.76,.87},
        {-.54,.94,-.89,1,.07,.77,.94},{-.02,.89,-.51,.72,.06,.73,.95},
        {.59,.58,-.16,.36,0,.77,.97},{.9,.3,.03,.13,-.02,.77,.9},
        {1,.12,.035,.048,-.037,.82,.73}
    };
    static constexpr FSlice Ivory[]={
        {-1,.71,-1,.87,0,.93,.74},{-.88,.94,-.92,1,.025,.86,.93},
        {-.63,1,-.68,.93,.05,.9,.79},{-.25,.99,-.36,.82,.09,.89,.94},
        {.12,.88,-.17,.71,.12,.93,.87},{.51,.62,-.07,.49,.06,.91,.92},
        {.82,.17,-.22,.24,0,.94,.93},{1,-.24,-.32,.06,-.05,.96,.9}
    };
    static constexpr FSlice Nail[]={
        {-1,.41,-1,.78,0,.82,.54},{-.87,.64,-.88,.97,-.02,.72,.91},
        {-.66,.88,-.59,1,0,.69,.87},{-.29,1,-.26,.87,.02,.71,.93},
        {.11,.86,-.08,.71,.03,.73,.98},{.42,.61,-.09,.5,0,.71,.92},
        {.78,.08,-.28,.28,-.04,.79,.96},{1,-.5,-.59,.06,-.08,.88,.83}
    };
    static constexpr FSlice Ram[]={
        {-1,.7,-.84,.81,0,.86,.58},{-.94,.8,-.89,.97,.02,.79,.86},
        {-.81,.96,-.77,1,.04,.75,.96},{-.47,.99,-.64,.94,.01,.76,.87},
        {-.13,.99,-.48,.83,-.03,.81,.89},{.18,.88,-.41,.72,-.1,.76,.79},
        {.49,.69,-.34,.55,-.13,.74,.91},{.8,.41,-.28,.36,-.12,.81,.84},
        {1,.24,-.34,.29,-.08,.83,.77}
    };
    static constexpr FSlice Fibre[]={
        {-1,.23,-.55,.34,-.15,.94,.73},{-.86,.53,-.81,.59,-.08,.97,.83},
        {-.59,.92,-.89,.88,0,.92,.91},{-.22,1.02,-.8,1,.07,.94,.97},
        {.11,.93,-.67,.92,.1,.94,.95},{.49,.63,-.52,.69,.11,.89,.87},
        {.79,.26,-.52,.51,.03,.91,.78},{1,.07,-.29,.29,.03,.87,.72}
    };
    static constexpr FSlice Cloth[]={
        {-1,.89,-.94,.89,0,.86,.78},{-.91,.97,-.99,.98,.01,.87,.92},
        {-.74,.94,-.96,.92,.02,.83,.83},{-.16,.92,-.89,.91,.01,.83,.71},
        {.28,.96,-.97,.93,0,.86,.87},{.61,.92,-.97,.89,0,.87,.76},
        {.92,.99,-.98,.96,-.04,.84,.96},{1,.91,-.92,.91,-.03,.84,.81}
    };
    static constexpr FSlice Scute[]={
        {-1,.41,-.97,.72,0,.76,.72},{-.88,.69,-1,.99,0,.67,.88},
        {-.54,.84,-.78,1,-.02,.75,.92},{-.18,.93,-.55,.85,-.03,.76,.97},
        {.15,.91,-.31,.71,-.02,.76,.85},{.48,.71,-.19,.49,0,.7,.94},
        {.74,.39,-.12,.28,0,.71,.93},{1,.01,-.09,.055,.045,.74,.82}
    };
    static constexpr FSlice Torn[]={
        {-1,.04,-.67,.85,.16,.54,.51},{-.84,.15,-.59,.93,.16,.59,.69},
        {-.58,.37,-.48,.83,.1,.6,.82},{-.24,.62,-.27,.89,-.02,.56,.83},
        {.18,.68,-.18,.97,-.11,.52,.94},{.56,.47,-.54,1,-.1,.54,.85},
        {.88,.27,-.74,.97,-.04,.56,.81},{1,.07,-.69,.84,0,.61,.53}
    };
    // A keeper's overglove. +Z follows the long axis from the wrist to
    // the tip. X is depth, positive on the back of the hand. The broad
    // contact face and finger pads are flatter than the knuckle seams.
    static constexpr FSlice PalmForm[]={
        {-1,.47,-.56,.53,.03,.81,.54},{-.92,.68,-.71,.64,.01,.86,.78},
        {-.78,.71,-.75,.65,-.01,.79,.83},{-.70,.69,-.70,.65,-.02,.79,.65},
        {-.56,.78,-.86,.71,-.03,.74,.95},{-.33,.84,-.99,.81,-.03,.71,.91},
        {-.12,.87,-1,.91,-.01,.70,.89},{.09,.90,-.88,.95,.015,.75,.86},
        {.38,.93,-.79,.985,.01,.65,.92},{.51,.88,-.74,.99,.01,.60,.79},
        {.71,.945,-.81,1.,.002,.68,.94},{.82,.935,-.77,.99,0,.73,.99},
        {.92,.72,-.63,.95,.01,.71,.83},{1.,.22,-.27,.831,0,.68,.66}
    };
    static constexpr FSlice Phalanx[]={
        {-1,.34,-.26,.24,0,.82,.48},{-.91,.73,-.66,.67,.03,.82,.77},
        {-.78,.928,-.85,.94,.016,.76,.97},{-.62,.988,-.91,1.,0,.69,.93},
        {-.47,.917,-.92,.972,0,.68,.86},{-.31,.867,-.946,.91,0,.72,.89},
        {-.08,.848,-.952,.89,.003,.73,.91},{.13,.893,-.91,.88,.002,.73,.93},
        {.34,.908,-.849,.89,-.02,.70,.89},{.55,1.,-.834,.976,-.02,.73,.98},
        {.71,.965,-.81,.95,-.018,.76,.96},{.84,.86,-.74,.862,.003,.84,.88},
        {.95,.61,-.54,.633,0,.9,.68},{1,.24,-.28,.29,0,.9,.55}
    };
    static constexpr FSlice FingerEnd[]={
        {-1,.18,-.22,.19,0,.81,.52},{-.89,.733,-.716,.708,.014,.86,.79},
        {-.707,.955,-.852,.965,.013,.76,.91},{-.52,.98,-.889,1.,.002,.68,.96},
        {-.35,.937,-.87,.99,.0,.7,.89},{-.18,.90,-.94,.987,-.02,.73,.93},
        {.12,.817,-.997,.971,-.018,.74,.95},{.39,.714,-.98,.933,-.013,.72,.97},
        {.60,.585,-.902,.864,-.002,.78,.93},{.79,.453,-.777,.746,.0,.86,.9},
        {.913,.285,-.585,.571,.015,.94,.94},{.97,.113,-.41,.332,.0,.93,.86},
        {1.,-.076,-.23,.145,0,.93,.82}
    };
    static constexpr FSlice SleeveForm[]={
        {-1,.9,-.89,.94,.03,.9,.76},{-.95,.98,-.956,1.,.012,.89,.87},
        {-.85,.97,-.911,.99,0,.91,.95},{-.66,.897,-.873,.92,-.021,.91,.92},
        {-.41,.896,-.882,.9,-.031,.87,.92},{-.14,.841,-.824,.821,-.025,.89,.94},
        {.09,.791,-.781,.792,-.02,.9,.92},{.26,.796,-.711,.739,-.024,.89,.89},
        {.45,.783,-.68,.724,.01,.91,.88},{.71,.74,-.736,.71,.02,.93,.87},
        {.84,.68,-.68,.65,.01,.92,.94},{.919,.596,-.552,.588,0,.89,.74},
        {1.,.56,-.54,.548,0,.9,.58}
    };
    static constexpr FSlice Vambrace[]={
        {-1,.874,-.863,.876,0,.89,.6},{-.956,.973,-.976,.971,0,.9,.79},
        {-.891,.983,-.988,.984,0,.88,.96},{-.769,.947,-.94,.95,0,.89,.9},
        {-.714,.917,-.908,.91,0,.89,.61},{-.668,.939,-.946,.94,0,.89,.87},
        {-.377,.901,-.917,.911,0,.89,.97},{.11,.868,-.879,.87,-.01,.88,.91},
        {.41,.843,-.855,.86,0,.89,.97},{.52,.812,-.811,.82,0,.89,.68},
        {.59,.783,-.792,.796,0,.88,.52},{.649,.872,-.867,.882,0,.9,.84},
        {.755,.907,-.91,.898,0,.91,.98},{.86,.897,-.897,.891,0,.94,.96},
        {.949,.818,-.827,.829,0,.92,.87},{1.,.72,-.723,.721,0,.92,.64}
    };
    static constexpr FSlice Thenar[]={
        {-1,.332,-.31,.25,-.06,.85,.69},{-.87,.721,-.669,.627,-.041,.81,.82},
        {-.64,.915,-.904,.938,-.03,.76,.93},{-.42,.966,-1.,1.,-.015,.78,.96},
        {-.23,.89,-.96,.91,.0,.77,.93},{.001,.79,-.831,.839,.05,.79,.88},
        {.29,.712,-.654,.76,.127,.8,.94},{.51,.652,-.488,.63,.195,.87,.89},
        {.77,.628,-.303,.44,.22,.86,.91},{.897,.57,-.199,.364,.24,.89,.8},
        {1,.34,.014,.18,.201,.95,.69}
    };
    // The eastern settlements. People use the same normalized reach
    // and joint pivots as the watch animations. Eyes sit at Z=0 on
    // the face and a chin at the lower edge leaves room for a scarf.
    static constexpr FSlice KeeperHead[]={
        {-1,.57,.21,.19,0,.86,.57},{-.94,.724,.024,.408,0,.83,.68},
        {-.82,.745,-.328,.58,0,.79,.89},{-.708,.72,-.589,.69,0,.792,.92},
        {-.55,.753,-.788,.796,0,.757,.94},{-.412,.754,-.862,.888,0,.788,.93},
        {-.32,.765,-.928,.961,0,.83,.94},{-.174,.799,-.98,1,0,.854,.98},
        {-.061,.766,-1.024,.988,0,.859,.91},{.04,.757,-1.039,.97,0,.84,.85},
        {.142,.82,-1.037,.985,0,.83,.98},{.298,.824,-1.01,.982,0,.867,.991},
        {.47,.739,-.943,.92,0,.897,.977},{.651,.59,-.825,.809,0,.93,.939},
        {.807,.396,-.66,.643,0,.979,.89},{.934,.147,-.457,.392,0,.99,.8},
        {1.,-.066,-.229,.138,0,.949,.69}
    };
    static constexpr FSlice HairShell[]={
        {-1,-.28,-.868,.51,.014,.89,.54},{-.83,.073,-.966,.769,0,.86,.6},
        {-.62,.376,-.991,.902,-.02,.915,.66},{-.44,.655,-1.,.973,-.02,.85,.82},
        {-.18,.894,-.97,1.,-.013,.831,.79},{-.096,.978,-.961,1.,.01,.92,.892},
        {.023,1.02,-.942,.965,.018,.914,.985},{.217,.982,-.872,.931,.048,.924,.897},
        {.421,.871,-.787,.869,.056,.949,.958},{.622,.756,-.638,.746,.039,.91,.89},
        {.811,.512,-.503,.56,.081,.95,.89},{.927,.354,-.267,.33,.128,.88,.936},
        {1.,.12,-.091,.115,.153,.98,.7}
    };
    static constexpr FSlice HatBlock[]={
        {-1,.858,-.872,.85,0,.85,.48},{-.91,.974,-.989,.98,0,.82,.78},
        {-.78,.987,-.964,.985,0,.81,.995},{-.741,.939,-.913,.937,0,.8,.59},
        {-.672,.97,-.948,.97,0,.812,.674},{-.32,.969,-.928,.973,0,.86,.77},
        {-.24,1.,-.94,1.,0,.826,.94},{-.19,.952,-.91,.964,.007,.88,.66},
        {.068,.935,-.861,.914,.02,.952,.86},{.631,.832,-.778,.846,.087,.854,.94},
        {.816,.751,-.674,.769,.115,.84,1.},{.92,.616,-.498,.589,.08,.83,.76},
        {.972,.189,-.152,.188,.073,.85,.69},{1.,.073,-.062,.076,.071,.864,.581}
    };
    static constexpr FSlice Frock[]={
        {-1,.918,-.982,.991,0,.781,.54},{-.96,.944,-1.,1.,0,.71,.853},
        {-.912,.941,-.98,.989,0,.727,.736},{-.72,.89,-.911,.961,0,.77,.874},
        {-.398,.75,-.779,.822,0,.765,.77},{-.348,.722,-.705,.793,0,.714,.585},
        {-.225,.726,-.714,.782,0,.749,.796},{-.15,.84,-.771,.832,0,.714,.946},
        {.14,.931,-.841,.883,0,.671,.869},{.41,1.,-.897,.965,0,.724,.916},
        {.663,.931,-.924,1.,0,.655,.946},{.762,.828,-.855,.93,0,.714,.893},
        {.942,.564,-.576,.568,0,.785,.884},{1.,.425,-.464,.387,0,.76,.571}
    };
    static constexpr FSlice Knitted[]={
        {-1,.71,-.729,.685,0,.884,.49},{-.82,.88,-.861,.898,0,.88,.86},
        {-.56,.986,-.89,.951,.012,.862,.931},{-.354,.881,-.845,.892,0,.813,.592},
        {-.26,.939,-.894,.922,-.016,.886,.844},{-.038,1.,-.956,.982,-.04,.898,1.},
        {.193,.949,-.931,.963,-.027,.876,.893},{.324,.879,-.862,.909,-.019,.839,.619},
        {.494,.913,-.955,.957,.005,.861,.806},{.72,.932,-.978,.977,.031,.861,.97},
        {.9,.862,-.856,.878,.039,.865,.884},{1.,.656,-.633,.703,0,.894,.589}
    };
    static constexpr FSlice Rucksack[]={
        {-1,.693,-.589,.762,.007,.416,.57},{-.943,.882,-.887,.917,.013,.511,.86},
        {-.798,.941,-.952,.964,.021,.493,.909},{-.578,.973,-.972,1.,.023,.425,.896},
        {-.344,.939,-.914,.943,.015,.488,.864},{-.21,.938,-.958,.961,0,.395,.94},
        {.167,.893,-.897,.914,-.012,.479,.869},{.212,.828,-.849,.891,-.01,.456,.511},
        {.272,.973,-.962,.982,-.016,.449,.746},{.34,1.,-1.,1.,-.022,.433,.944},
        {.591,.926,-.976,.981,-.021,.451,.917},{.827,.852,-.866,.945,-.02,.464,.941},
        {.937,.722,-.631,.792,-.027,.546,.812},{1.,.459,-.231,.641,0,.628,.738}
    };
    static constexpr FSlice Gaiter[]={
        {-1,.914,-.981,.83,.027,.526,.41},{-.934,1.,-1.,.963,.032,.554,.724},
        {-.755,1.,-.986,.99,.033,.577,.69},{-.7,.943,-.933,.918,.041,.581,.484},
        {-.625,.986,-.918,.964,.041,.6,.891},{-.41,.901,-.914,.944,.028,.648,.943},
        {-.298,.798,-.907,.87,.019,.647,.84},{-.219,.464,-.881,.84,.024,.741,.908},
        {-.064,.133,-.824,.693,.021,.82,.91},{.323,.023,-.891,.684,0,.81,.86},
        {.611,.042,-.899,.71,-.011,.846,.789},{.72,.086,-.942,.739,.006,.79,.51},
        {.826,.1,-.969,.805,.001,.815,.966},{.964,.056,-.916,.769,-.01,.84,.756},
        {1.,-.092,-.811,.622,-.03,.9,.556}
    };
    static constexpr FSlice Thatch[]={
        {-1,.39,-.914,.389,-.236,.786,.623},{-.854,.668,-.994,.748,-.173,.703,.797},
        {-.46,.929,-.978,.98,-.13,.719,.911},{-.114,.98,-.805,.962,.013,.724,.958},
        {.19,.924,-.631,.88,.066,.824,.861},{.412,.841,-.515,.711,.159,.775,.853},
        {.691,.724,-.194,.494,.262,.709,.924},{.864,.564,.018,.262,.253,.842,.774},
        {1.,.323,.165,.077,.197,.861,.566}
    };
    static constexpr FSlice Shoulder[]={
        {-1,.51,-.434,.492,.02,.85,.587},{-.935,.78,-.762,.735,0,.91,.81},
        {-.76,.962,-.941,.952,-.017,.905,.963},{-.571,.989,-.988,.985,.012,.85,.891},
        {-.26,.965,-.897,.909,.003,.915,.918},{-.159,.886,-.836,.885,-.017,.884,.813},
        {-.037,.826,-.896,.904,-.022,.911,.919},{.157,.812,-.849,.826,.013,.882,.869},
        {.377,.848,-.815,.813,.028,.9,.956},{.514,.702,-.729,.771,.019,.935,.675},
        {.631,.764,-.771,.788,.022,.939,.87},{.784,.689,-.721,.697,.033,.918,.929},
        {.932,.537,-.605,.536,.044,.902,.754},{1.,.325,-.352,.344,.03,.93,.533}
    };
    static constexpr FSlice Legging[]={
        {-1,.709,-.638,.69,.037,.9,.52},{-.882,.941,-.925,.911,0,.861,.743},
        {-.692,.984,-.998,.989,0,.861,.92},{-.489,.92,-.99,.946,-.011,.859,.869},
        {-.193,.865,-.961,.882,-.031,.866,.958},{.145,.887,-.81,.816,-.019,.854,.918},
        {.371,.811,-.819,.796,.011,.909,.837},{.506,.824,-.824,.809,.023,.852,.918},
        {.676,.741,-.722,.776,.022,.823,.863},{.777,.765,-.79,.743,.018,.882,.929},
        {.854,.707,-.718,.702,.018,.852,.766},{.941,.646,-.579,.619,.028,.83,.769},
        {1.,.35,-.312,.387,.026,.933,.547}
    };
    static constexpr FSlice Blanket[]={
        {-1,.763,-.723,.689,.01,.872,.637},{-.972,.971,-.943,.934,0,.919,.98},
        {-.911,1.,-.976,.978,-.018,.927,.894},{-.814,.99,-.962,.96,-.015,.898,.891},
        {-.72,.884,-.877,.871,.003,.876,.72},{-.651,.973,-.953,.942,.018,.953,.909},
        {-.251,.975,-.934,.927,.019,.91,.951},{.121,.975,-.987,.963,.006,.947,.867},
        {.629,.949,-.963,.964,-.008,.885,.957},{.721,.889,-.887,.885,-.011,.873,.69},
        {.818,.963,-.967,.961,-.021,.923,.878},{.929,.989,-.993,.996,-.02,.89,.919},
        {.972,.934,-.957,.921,-.003,.886,.955},{1.,.724,-.767,.793,0,.932,.619}
    };
    static constexpr FSlice Pennant[]={
        {-1,.523,-.812,.73,.018,.419,.57},{-.874,.522,-.927,.816,-.01,.539,.69},
        {-.451,.771,-.747,.789,-.109,.448,.868},{-.139,.819,-.616,.813,-.053,.415,.94},
        {.231,.467,-.921,.864,.002,.517,.834},{.457,.371,-.966,.921,.091,.49,.944},
        {.716,.616,-.849,.881,.132,.441,.84},{.92,.987,-.32,.89,.172,.52,.869},
        {1.,.914,-.177,.819,.158,.491,.583}
    };
    // Narrow bridge and low muzzle. The upright cheek fans grow behind
    // the eyes so the nose can turn independently of the shoulder ruff.
    static constexpr FSlice Vixen[]={
        {-1,.099,-.454,.378,0,.99,.55},{-.904,.301,-.691,.597,.0,1.06,.73},
        {-.736,.56,-.794,.821,0,1.08,.912},{-.577,.858,-.858,.922,0,1.25,.94},
        {-.431,.956,-.901,.974,.0,1.34,.891},{-.332,.982,-.922,.982,0,1.39,.74},
        {-.24,1.,-.941,.972,0,1.38,.967},{-.107,.902,-.966,.973,0,1.19,.94},
        {.046,.671,-.982,.964,.0,1.07,.94},{.20,.501,-.997,.914,0,1.026,.918},
        {.324,.451,-.999,.884,0,.954,.96},{.413,.424,-.977,.873,.0,.916,.956},
        {.582,.377,-.892,.817,0,.925,.915},{.77,.268,-.764,.703,.0,.968,.89},
        {.904,.138,-.652,.522,0,.93,.84},{.975,-.063,-.493,.299,0,.967,.928},
        {1.,-.195,-.37,.154,0,.951,.833}
    };
    static constexpr FSlice Cup[]={
        {-1,.488,-.651,.58,0,.897,.627},{-.878,.763,-.813,.811,0,.874,.851},
        {-.74,.973,-.945,.954,.0,.793,.893},{-.558,.991,-.996,.986,.0,.711,.924},
        {-.331,.948,-.962,.974,.015,.698,.909},{.006,.813,-.859,.852,.023,.69,.874},
        {.332,.538,-.748,.692,.013,.703,.891},{.663,.217,-.592,.47,.022,.752,.83},
        {.892,-.127,-.517,.243,.014,.824,.687},{.981,-.231,-.476,.128,0,.872,.61},
        {1.,-.306,-.418,.066,0,.912,.612}
    };
    static constexpr FSlice Plume[]={
        {-1,.237,-.536,.379,-.068,.916,.608},{-.887,.464,-.673,.542,-.059,.886,.78},
        {-.596,.691,-.773,.762,-.044,.92,.89},{-.324,.876,-.878,.926,-.013,.984,.929},
        {-.082,.982,-.974,.99,0,1.026,.932},{.104,.992,-.972,.985,.019,1.022,.93},
        {.306,.953,-.853,.898,.033,.98,.92},{.51,.922,-.679,.791,.047,.99,.909},
        {.715,.876,-.358,.61,.052,1.034,.844},{.897,.725,.053,.322,.052,.957,.922},
        {1.,.619,.364,.139,.036,.924,.77}
    };
    static constexpr FSlice Print[]={
        {-1,.626,-.623,.727,.0,.878,.59},{-.937,.86,-.836,.904,0,.813,.64},
        {-.75,.992,-.917,.983,-.01,.848,.756},{-.47,.994,-.982,.987,0,.86,.891},
        {-.124,.923,-.997,.904,0,.896,.92},{.134,.747,-.953,.847,.01,.917,.94},
        {.299,.46,-.89,.743,.02,.933,.976},{.418,.176,-.876,.706,.025,.942,.951},
        {.712,-.023,-.842,.619,.039,.931,.856},{.916,-.047,-.782,.531,.028,.919,.78},
        {1.,-.176,-.719,.367,.015,.89,.65}
    };
    static constexpr FPattern Pattern[]={
        lathe(Runner,64,3),lathe(Jaw),lathe(Hood,60,3),lathe(Pouch,56,3),lathe(Coat,52,3),
        lathe(Mask,64,3),lathe(Mantle,44,3),lathe(Cap),lathe(Shoe,28),lathe(Mitten,24),
        lathe(Arch,14,1),lathe(Femur,16,1),lathe(Fang,12,1),lathe(Ivory,18,2),lathe(Nail,14,1),
        lathe(Ram,24,4),lathe(Fibre,12,1),lathe(Cloth,18,2),lathe(Scute,16,1),lathe(Torn,56,2),
        lathe(PalmForm,52,4),lathe(Phalanx,28,3),lathe(FingerEnd,32,3),
        lathe(SleeveForm,48,5),lathe(Vambrace,40,3),lathe(Thenar,36,4),
        lathe(KeeperHead,64,3),lathe(HairShell,52,3),lathe(HatBlock,36,2),
        lathe(Frock,44,3),lathe(Knitted,32,3),lathe(Rucksack,36,2),lathe(Gaiter,28,2),
        lathe(Thatch,18,2),lathe(Shoulder,26,2),lathe(Legging,28,2),
        lathe(Blanket,36,2),lathe(Pennant,20,2),
        lathe(Vixen,64,3),lathe(Cup,40,3),lathe(Plume,42,3),lathe(Print,32,3)
    };
    static_assert(UE_ARRAY_COUNT(Pattern)==LibraryEnd-Skull);
    check(Kind>=Skull && Kind<LibraryEnd);
    return Pattern[Kind-Skull];
}
// Direct the ridges and folds along the profile. Darken cavities in vertex
// paint rather than painting a second, displaced copy of the face.
static double lobe(double T,double Radius)
{
    const double Q=FMath::Min(1.,FMath::Abs(T)/Radius);
    return FMath::Square(1.-Q*Q);
}
static double signedPower(double X,double Exponent)
{
    return FMath::Abs(X)<1.e-8? 0. : FMath::Sign(X)*FMath::Pow(FMath::Abs(X),Exponent);
}
static FMark Tool(int Kind,const FSlice& S,double A)
{
    double Co,Si;
    FMath::SinCos(&Si,&Co,A);
    const double W=signedPower(Si,S.Curve),H=signedPower(Co,S.Curve);
    const double Z=S.Z, T=.5+.5*Z;
    const double C=.5*(S.FrontEdge+S.RearEdge), R=.5*(S.FrontEdge-S.RearEdge);
    const double Face=FMath::Max(0.,Co);
    double X=C+R*H,Y=S.Lean+S.Width*W, Up=Z, Tone=S.Tone;
    const double Haze=.45*FMath::Cos(6*A+Z*5)+.4*FMath::Sin(9*A-2.7*Z)+.15*FMath::Cos(13*A+Z*11);
    const double Shear=FMath::Sin(2*A+1.76*Z)*FMath::Square(1.-Z*Z);
    const auto Ring=[&](double D)
    {
        X+=D*H*R;
        Y+=D*W*S.Width;
    };
    Ring(Haze*(Kind==Caul||Kind==Belly||Kind==OilCoat?.039:.018));
    Tone+=.055*Haze;
    switch(Kind)
    {
    case FoxHead:
    {
        const double Side=FMath::Abs(Y);
        const double Brow=lobe(Side-.53,.273)*lobe(Z-.354-.12*(Side-.54),.138);
        const double Eye=lobe(Side-.502,.226)*lobe(Z-.189-.13*(Side-.52),.125);
        const double Jowl=lobe(Z+.243,.41)*lobe(Side-.65,.416);
        const double Bridge=lobe(Y,.301)*lobe(Z+.03,.318);
        const double Muzzle=lobe(Y,.36)*lobe(Z+.323,.263);
        X+=Face*(.1*Brow-.127*Eye-.257*Jowl+.084*Bridge+.049*Muzzle);
        const double Cheek=lobe(Side-.873,.29)*lobe(Z+.37,.731);
        const double Clumps=FMath::Cos(12*A-6*Z)+.4*FMath::Sin(22*A-13*Z);
        Y+=Cheek*Y*(.084+.031*Clumps);
        Tone+=Face*(.089*Brow-.26*Eye-.09*Jowl+.045*Bridge)+.044*Clumps*Cheek;
        break;
    }
    case FoxEar:
    {
        // The ear's lip returns toward the muzzle on both sides.
        const double Well=lobe(W,.818)*lobe(Z+.09,1.013)*Face;
        const double Edge=lobe(FMath::Abs(W)-.73,.182)*Face;
        X+=R*(.23*Edge-1.12*Well);
        Tone+=.098*Edge-.47*Well-.266*lobe(Z-.83,.282);
        break;
    }
    case FoxBrush:
    {
        const double Tuft=FMath::Sin(11*A-5.9*Z)+.53*FMath::Sin(19*A-7.45*Z);
        Ring(.057*Tuft+.028*Shear);
        Up+=.038*(1-Z*Z)*Tuft;
        Tone+=.052*Tuft;
        break;
    }
    case FoxPaw:
    {
        const double Toe=Face*lobe(Z+.39,.66);
        const double Stripe=Toe*(lobe(Y,.079)+.7*lobe(FMath::Abs(Y)-.52,.121));
        X-=.114*Stripe;
        Tone-=.222*Stripe;
        break;
    }
    case KeeperFace:
    {
        // Build the mask around the brows and the root of the nose.
        // Creases are shallow enough that the eyes, lashes, lower lip and
        // whiskers can fit to the final front surface without poking through.
        const double Side=FMath::Abs(Y);
        const double Bridge=lobe(Y,.184)*lobe(Z+.098,.342);
        const double Tip=lobe(Y,.213)*lobe(Z+.304,.139);
        const double Ala=lobe(Side-.137,.128)*lobe(Z+.353,.102);
        const double Socket=lobe(Side-.369,.279)*lobe(Z-.009,.139);
        const double Ridge=lobe(Side-.369,.327)*lobe(Z-.146+.13*(Side-.37),.094);
        const double Cheek=lobe(Side-.576,.319)*lobe(Z+.197,.191);
        const double Smile=lobe(Y,.362)*lobe(Z+.543-.4*Side*Side,.071);
        const double Fold=lobe(Side-.274+.43*(Z+.437),.052)*lobe(Z+.473,.188);
        const double Fine=lobe(Y,.245)*lobe(Z+.78,.135);
        Ring(-.013*Haze);
        const double Frontal=Face*Face;
        X+=Frontal*(.194*Bridge+.163*Tip+.071*Ala-.118*Socket+.042*Ridge+
            .046*Cheek+.035*Smile-.012*Fold+.037*Fine);
        Tone+=Frontal*(.066*Bridge+.057*Tip-.175*Ala-.255*Socket+
            .048*Ridge+.064*Cheek-.057*Smile-.092*Fold+.031*Fine);
        break;
    }
    case HairCap:
    case Lock:
    {
        const double Flow=A+.29*Z+.21*FMath::Sin(A*2.-Z*1.61)+.017*Haze;
        const double Strand=FMath::Cos(9.*Flow)+.34*FMath::Cos(16*Flow+1.72);
        const double Root=lobe(Z+.55,.53);
        const double Twist=lobe(Z+.18,.86);
        if(Kind==HairCap)
        {
            // A parting to one side and a small kick at the nape.
            const double Part=lobe(Y-.337-.09*Z,.134)*Face*lobe(Z-.366,.77);
            X-=.09*Part+.101*Root*(1.-Face);
            Up+=.053*Strand*Twist+.061*FMath::Sin(3.*A-.4)*Twist;
            Tone-=.205*Part;
        }
        Ring(.029*Strand+.032*Shear);
        Tone+=.155*Strand;
        break;
    }
    case FeltHat:
    {
        const double Top=lobe(Z-.97,.42);
        const double Crease=lobe(Y,.33)*Top;
        // A pinched, rain-softened crown. Keep the rim on a level plane.
        const double Pinch=lobe(Z-.531,.458)*lobe(FMath::Abs(Y)-.419,.322)*Face;
        Up-=.224*Crease;
        X-=.153*Pinch;
        Y-=.133*Pinch*Y;
        Tone-=.25*Crease+.131*Pinch;
        break;
    }
    case KeeperCoat:
    case Smock:
    case Trouser:
    {
        // Compression at the belt and joint, with a broader flatter
        // surface between folds where it can carry a pocket or a strap.
        const bool LongCoat=Kind==KeeperCoat;
        const double Summit=LongCoat ? -.311 : .64;
        const double ClothWave=FMath::Cos(A*7.+Z*1.8+.46*Haze);
        const double Gather=FMath::Cos(16.*Z+4.7*Si-1.39*Co);
        const double Gathered=lobe(Z-Summit,.478);
        const double Lapel=LongCoat ? Face*lobe(Y-.046,.059) : 0.;
        const double Thickness=.022*ClothWave+.057*Gathered*Gather+.014*Shear-.032*Lapel;
        Ring(Thickness);
        if(LongCoat)
        {
            Up-=.042*Face*lobe(1.+Z,.491);
            Tone-=.112*Lapel;
        }
        Tone+=1.34*Thickness+.045*ClothWave;
        break;
    }
    case Pack:
    {
        const double Bind=lobe(FMath::Abs(Y)-.588,.089);
        const double BellyBand=lobe(Z-.236,.047);
        const double Wrinkle=lobe(FMath::Abs(Y)-.68,.269)*FMath::Cos(Z*19.-3.*Si);
        Ring(.026*Wrinkle-.038*Bind-.012*BellyBand);
        Tone+=.055*Wrinkle-.112*Bind-.23*BellyBand;
        break;
    }
    case FieldBoot:
    {
        // Compress the vamp over the instep. The heel and toe have
        // distinct contact pads separated by the short arch of the sole.
        const double Instep=lobe(Z+.189,.277);
        const double Rubber=lobe(Z+1.,.213);
        const double Groove=FMath::Cos(32.*X)*FMath::Abs(Si);
        Ring(.025*Instep*FMath::Cos(Y*7.+Z*36.)+.024*Groove*Rubber);
        Up+=.075*lobe(X+.058,.457)*Rubber;
        Tone+=.129*Groove*Rubber;
        break;
    }
    case Roll:
    case Wrap:
    case HoodTail:
    {
        const double Fold=Kind==HoodTail ? FMath::Cos(Y*6.+2.31*Z) :
            FMath::Cos(A*4.-3.72*Z+.62*Si);
        const double Seam=lobe(FMath::Abs(Y)-.85,.131);
        const double Bulge=.031*Fold+.021*Shear;
        Ring(Bulge);
        if(Kind==Wrap) Up-=.186*Face+.09*FMath::Cos(2.*A+1.8*Z);
        if(Kind==Roll) Up-=.084*Z*(1.-FMath::Abs(H))*lobe(FMath::Abs(Z)-1.,.27);
        if(Kind==HoodTail) {X+=.19*Fold; Up+=.081*Y*T;}
        Tone+=.091*Fold-.103*Seam;
        break;
    }
    case GlovePalm:
    {
        // Four tendons under the hide. The knuckle row climbs slightly
        // toward the centre of the hand, flattening out at either edge.
        double Cord=0.;
        for(double Offset:{-.707,-.235,.235,.707})
        {
            const double Dist=Y-Offset*(.834+.178*Z);
            Cord+=lobe(Dist,.174)*lobe(Z-.34,.88)+
                1.8*lobe(Dist,.235)*lobe(Z-.74+.18*FMath::Abs(Y),.18);
        }
        const double Fan=Face*Cord;
        const double Valley=lobe(Z+.16+.23*W+.069*FMath::Cos(3.14*W),.084)*FMath::Max(-Co,0.);
        X+=.065*Fan+.085*Valley;
        Tone+=.071*Fan-.18*Valley;
        break;
    }
    case Finger:
    case FingerPad:
    case ThumbWeb:
    {
        const double Flute=lobe(Z+.40+.12*Co+.066*W,.099)+.69*lobe(Z+.138+.144*Co+.057*W,.093);
        const double Strain=lobe(Z-.344+.15*W,.081);
        const double Stitch=lobe(FMath::Abs(W)-.99,.049);
        const double Crease=(.4+.49*Face)*Flute+.61*Strain*FMath::Max(0.,-Co);
        Ring(.017*Stitch-.081*Crease);
        Tone+=.04*Stitch-.218*Crease;
        break;
    }
    case Forearm:
    {
        const double Kink=FMath::Sin(18.1*Z+2.75*W+1.63*H);
        const double Knot=lobe(Z-.613,.84);
        const double Fold=Knot*lobe(Kink+.849,.719);
        const double Bias=.053*Shear+.051*FMath::Cos(5*A+1.634*Z)*Knot;
        Ring(Bias+.084*Kink*Knot-.052*Fold);
        Tone+=.126*Kink*Knot-.178*Fold;
        break;
    }
    case WristCuff:
    {
        const double Stitch=lobe(Z-.26+.021*Si,.048);
        const double Warp=.009*FMath::Cos(9*A+Z)+.012*Shear;
        Ring(Warp-.029*Stitch);
        Tone+=Warp-.138*Stitch;
        break;
    }
    case Skull:
    {
        // The orbits tilt towards the thin, broken nasal bridge. A narrow
        // temple falls away behind each zygomatic arch.
        const double Side=FMath::Abs(Y);
        const double Brow=.16+.42*(Side-.42);
        const double Socket=Face*lobe(Z+.12-.44*(Side-.37)+Y*.04,.31)*lobe(Side-.413,.32);
        const double BoneRim=Face*lobe(Z-Brow,.094)*lobe(Side-.48,.49);
        const double Sinus=Face*lobe(Y-.04,.139)*lobe(Z+.44,.228);
        const double Seam=Face*lobe(Y+.12*FMath::Sin(6.*Z),.045)*lobe(Z-.54,.44);
        X+=.12*BoneRim-.34*Socket-.20*Sinus-.02*Seam;
        const double Chin=Face*lobe(Z+.74,.23);
        X+=Chin*(.029*FMath::Cos(33*Y)+.065);
        Tone+=.14*BoneRim-.65*Socket-.53*Sinus-.21*Seam;
        Y*=1.-.065*lobe(Z+.02,.23)*lobe(Co-.14,.36);
        Up+=.019*Shear;
        break;
    }
    case Mandible:
        X+=.104*Face*lobe(Z+.64,.4)*lobe(Y,.49);
        X-=Face*.18*lobe(Z-.77,.43);
        Up+=.29*(1.-Co)*T*T-.12*Face*lobe(Y,.32);
        Tone-=.28*lobe(Z-.72,.51);
        break;
    case Caul:
    {
        const double Eye=lobe(Z-.13-.32*Y,.27)*lobe(Y-.43,.35)*Face;
        const double Brow=lobe(Z-.34-.35*Y,.085)*lobe(Y-.38,.58)*Face;
        const double Hanging=Face*lobe(Y-.59,.27)*lobe(Z+.24,.61);
        const double Mouth=Face*lobe(Y,.7)*lobe(Z+.46+.31*Y,.26);
        const double Fold=lobe(Z+.43+.14*W,.12)*lobe(Co-.16,.82);
        X+=.12*Brow-.22*Eye+.15*Hanging-.21*Mouth;
        Up+=.049*Shear-.196*Hanging+.028*Haze;
        Tone+=.09*Brow-.58*Eye-.49*Mouth-.27*Fold;
        Ring(-.06*Fold);
        break;
    }
    case Belly:
    {
        const double Sag=lobe(Z+.31,.72);
        const double Fold=lobe(Z+.66+.22*Co-.12*Si,.087);
        const double Furrow=Face*lobe(Z-.44*Y+.12,.094);
        const double Loops=FMath::Cos(31*Y-4.2*Z)*lobe(Z-.44*Y+.12,.33);
        X+=.09*Sag*Face;
        Ring(-.07*Fold-.076*Furrow+.02*Loops);
        Tone-=.34*Fold+.36*Furrow-.06*Loops;
        Up-=.14*Sag*Face;
        break;
    }
    case OilCoat:
    case Bandage:
    case Gauntlet:
    case Boot:
    {
        const double Ridge=FMath::Sin((Kind==OilCoat?15.:10.)*Z+2.6*W+2.1*Co);
        const double Fold=lobe(Ridge+.92,.67);
        const double M=Kind==Boot ? lobe(Z-.24,.58) : .57+.33*Si;
        Ring((.033*Ridge-.045*Fold)*M);
        Tone-=.22*M*Fold;
        if(Kind==OilCoat)
        {
            Up+=.061*Shear+.031*FMath::Cos(7*A+Z)*(1.-T);
            Y+=.022*FMath::Cos(5*A-2*Z);
        }
        else if(Kind==Gauntlet)
        {
            const double Knuckle=FMath::Cos(Y*10)*Face*lobe(Z+.64,.46);
            Ring(.087*Knuckle); Tone+=.095*Knuckle;
        }
        else if(Kind==Boot) Up-=.12*Face*Face*T;
        else Up+=.055*FMath::Sin(A+Z);
        break;
    }
    case WardenMask:
    {
        const double Cheek=FMath::Abs(Y);
        const double Vee=.28+.56*(Cheek-.49);
        const double Eyes=Face*lobe(Z-Vee+.215,.17)*lobe(Cheek-.47,.45);
        const double Brow=Face*lobe(Z-Vee,.17)*lobe(Cheek-.53,.61);
        const double Ridge=Face*lobe(Y,.25);
        const double Beak=Face*lobe(Y,.32)*lobe(Z+.28,.47);
        X+=.156*Ridge+.17*Brow-.21*Eyes+.19*Beak;
        Up+=.037*Shear-.16*Beak;
        Tone+=.083*Brow-.66*Eyes+.09*Ridge-.14*lobe(Cheek-.32,.1)*Face;
        Ring(.026*FMath::Cos(12*A-3*Z));
        break;
    }
    case Breastplate:
    case Pauldron:
    case Scale:
    {
        const double Boss=Face*lobe(W,.28);
        const double Cut=Face*lobe(FMath::Abs(W)-.52,.13);
        const double Shingle=lobe(Z-.34*FMath::Abs(W)+.54,.121);
        Ring(.127*Boss-.044*Cut-.049*Shingle);
        Up+=.18*(1.-FMath::Abs(W))*H*lobe(Z+.39,.92);
        Tone+=.08*Boss-.24*Cut-.197*Shingle;
        break;
    }
    case Horn:
    {
        const double Growth=FMath::Cos(36*Z+2.1*Co+.9*Haze);
        const double Gouge=FMath::Cos(7*A+Z*.95);
        Ring(.055*Growth+.034*Gouge);
        Tone+=.112*Growth+.08*Gouge;
        break;
    }
    case Fringe:
    {
        const double Ripple=.28*FMath::Sin(W*7+Z*1.3)+.09*FMath::Cos(W*14-Z);
        const double Hem=.28*lobe(W-.43,.25)+.42*lobe(W+.32,.22)+.17*lobe(W+.71,.19);
        X+=Ripple;
        // Keep longitudinal strips in order along the ragged hem.
        Up+=(Hem+.032*FMath::Sin(W*13.))*(1.-T);
        Tone+=.41*Ripple-.21*Hem;
        break;
    }
    default:
    {
        double Striation=FMath::Cos(6*A+1.2*Z);
        Tone+=.067*Striation;
        Ring(.047*Striation+.036*Shear);
        break;
    }
    }
    FMark Result;
    Result.P=FVector(X,Y,Up);
    Result.Value=float(FMath::Clamp(Tone,.16,1.));
    return Result;
}
}

void FModel::Build(int Kind)
{
    using namespace Section;
    const auto Form=Select(Kind);
    const int Around=Form.Around;
    const int Rows=(Form.Count-1)*Form.Along+1;
    const auto Id=[&](int Row,int I){return Row*(Around+1)+I;};
    Nodes.Reset(Id(Rows,0)+2*Around+2);
    Triangles.Reset(2*Rows*Around);
    FBox Bounds(ForceInit);
    for(int J=0;J<Rows;++J)
    {
        const int K=FMath::Min(Form.Count-2,J/Form.Along);
        const double T=double(J-K*Form.Along)/Form.Along;
        const auto Value=[&](double FSlice::* M)
        {
            const double A=Form.Knots[FMath::Max(0,K-1)].*M,B=Form.Knots[K].*M;
            const double C=Form.Knots[K+1].*M,D=Form.Knots[FMath::Min(Form.Count-1,K+2)].*M;
            const auto Grad=[](double L,double R)
            {
                return L*R>0. ? (2.*L*R)/(L+R) : 0.;
            };
            const double S=1.-T;
            return FMath::Lerp(B,C,T*T*(3.-2.*T))+S*T*(S*Grad(B-A,C-B)-T*Grad(C-B,D-C));
        };
        const FSlice S{Value(&FSlice::Z),Value(&FSlice::FrontEdge),Value(&FSlice::RearEdge),
            Value(&FSlice::Width),Value(&FSlice::Lean),Value(&FSlice::Curve),Value(&FSlice::Tone)};
        for(int I=0;I<=Around;++I)
        {
            const double A=(I%Around)*(2.*UE_DOUBLE_PI)/Around-UE_DOUBLE_PI;
            FMark Node=Tool(Kind,S,A);
            Node.UV=FVector2f(float(I)/Around,float(.5+.5*S.Z));
            Bounds+=Node.P;
            Nodes.Add(Node);
        }
    }
    const FVector Centre=Bounds.GetCenter();
    for(auto& Vertex:Nodes) Vertex.P=(Vertex.P-Centre)/Bounds.GetSize();

    for(int J=0;J<Rows;++J)
        for(int I=0;I<=Around;++I)
        {
            FMark& Node=Nodes[Id(J,I)];
            const FVector D=Nodes[Id(J,(I+1)%Around)].P-Nodes[Id(J,(I+Around-1)%Around)].P;
            const FVector L=Nodes[Id(FMath::Min(J+1,Rows-1),I)].P-Nodes[Id(FMath::Max(J-1,0),I)].P;
            // These coordinates occupy a unit cube. Near the tip of a
            // tapered ear the area of a valid microfacet falls below UE's
            // default normalization threshold. Reject true degeneracy only.
            const FVector Basis=FVector::CrossProduct(D,L);
            Node.Normal=Basis.GetSafeNormal(1.e-16);
            Node.Tangent=D.GetSafeNormal();
            if(I==Around || J==Rows-1) continue;
            const int V=Id(J,I),F=Id(J+1,I);
            Triangles.Add(FIntVector(V,F,F+1));
            Triangles.Add(FIntVector(V,F+1,V+1));
        }
    // Duplicate the endpoints so the cut planes do not blur the edges of
    // the wrapped surface. Every geometric edge is still welded on bake.
    for(int Row : {0,Rows-1})
    {
        const int Start=Nodes.Num();
        FVector Avg=FVector::ZeroVector;
        for(int I=0;I<Around;++I)
        {
            FMark Rim=Nodes[Id(Row,I)];
            Avg+=Rim.P;
            Rim.Normal=FVector(0,0,Row==0?-1.:1.);
            Rim.Tangent=FVector::ForwardVector;
            Rim.UV=FVector2f(float(.5+Rim.P.X),float(.5+(Row==0?-1.:1.)*Rim.P.Y));
            Nodes.Add(Rim);
        }
        // A torn hem folds back on itself in projection. Pair the two
        // lips across the thickness instead of pinning every tear to the
        // centre of a fan, which would pull a web across the slits.
        if(Kind==Fringe)
        {
            const auto Lip=[Start,Around](int I) { return Start+(I+Around)%Around; };
            const auto Triangle=[&](int A,int B,int C)
            {
                if(A==B || B==C || C==A) return;
                Triangles.Add(Row==0 ? FIntVector(A,B,C) : FIntVector(A,C,B));
            };
            for(int I=0;I<Around/2;++I)
            {
                const int A=Lip(Around/4+I), B=Lip(Around/4+I+1);
                const int C=Lip(Around/4-I-1), D=Lip(Around/4-I);
                Triangle(A,B,C);
                Triangle(A,C,D);
            }
            continue;
        }
        FMark Pole=Nodes[Start];
        Pole.P=Avg/Around;
        Pole.Value*=.78f;
        Pole.UV=FVector2f(float(.5+Pole.P.X),float(.5+(Row==0?-1.:1.)*Pole.P.Y));
        const int EndPoint=Nodes.Add(Pole);
        for(int I=0;I<Around;++I)
        {
            const int F=Start+I,G=Start+(I+1)%Around;
            Triangles.Add(Row==0 ? FIntVector(EndPoint,F,G) : FIntVector(EndPoint,G,F));
        }
    }
}

void Samples(int Kind,TArray<FVector>& Result)
{
    Result.Reset();
    if(Kind<Skull || Kind>=LibraryEnd) return;
    FModel Detail;
    Detail.Build(Kind);
    Result.Reserve(Detail.Nodes.Num());
    for(const FMark& Node:Detail.Nodes) Result.Add(Node.P);
}

double Front(int Kind,double Y,double Z)
{
    if(Kind<Skull || Kind>=LibraryEnd || !FMath::IsFinite(Y) || !FMath::IsFinite(Z)) return -1.;
    // A thread-local cache avoids tessellating for every stitch in a
    // garment. This is only called when the character art is first set up.
    struct FCatalog
    {
        FModel Round;
        int Current=0;
    };
    static thread_local FCatalog Catalog;
    if(Catalog.Current!=Kind) { Catalog.Round.Build(Kind); Catalog.Current=Kind; }
    const FModel& Mesh=Catalog.Round;
    double Depth=-1.;
    for(const auto& Tri:Mesh.Triangles)
    {
        const FVector A=Mesh.Nodes[Tri.X].P;
        const FVector B=Mesh.Nodes[Tri.Y].P-A,C=Mesh.Nodes[Tri.Z].P-A;
        const double Den=B.Y*C.Z-B.Z*C.Y;
        if(FMath::Abs(Den)<1.e-13) continue;
        const double U=((Y-A.Y)*C.Z-(Z-A.Z)*C.Y)/Den;
        const double V=(B.Y*(Z-A.Z)-B.Z*(Y-A.Y))/Den;
        if(U>=-1.e-7 && V>=-1.e-7 && U+V<=1.0000001)
            Depth=FMath::Max(Depth,A.X+B.X*U+C.X*V);
    }
    return Depth;
}
}
