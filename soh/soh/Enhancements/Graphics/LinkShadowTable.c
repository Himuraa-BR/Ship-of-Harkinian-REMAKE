// Posicao do SkelAnime dentro de cada tipo de personagem (usado pelas sombras)
#include <stddef.h>
#include "z64.h"
#include "src/overlays/actors/ovl_Bg_Dy_Yoseizo/z_bg_dy_yoseizo.h"
#include "src/overlays/actors/ovl_Boss_Dodongo/z_boss_dodongo.h"
#include "src/overlays/actors/ovl_Boss_Fd/z_boss_fd.h"
#include "src/overlays/actors/ovl_Boss_Fd2/z_boss_fd2.h"
#include "src/overlays/actors/ovl_Boss_Ganon/z_boss_ganon.h"
#include "src/overlays/actors/ovl_Boss_Ganon2/z_boss_ganon2.h"
#include "src/overlays/actors/ovl_Boss_Ganondrof/z_boss_ganondrof.h"
#include "src/overlays/actors/ovl_Boss_Goma/z_boss_goma.h"
#include "src/overlays/actors/ovl_Boss_Sst/z_boss_sst.h"
#include "src/overlays/actors/ovl_Boss_Tw/z_boss_tw.h"
#include "src/overlays/actors/ovl_Boss_Va/z_boss_va.h"
#include "src/overlays/actors/ovl_Demo_Du/z_demo_du.h"
#include "src/overlays/actors/ovl_Demo_Ec/z_demo_ec.h"
#include "src/overlays/actors/ovl_Demo_Go/z_demo_go.h"
#include "src/overlays/actors/ovl_Demo_Ik/z_demo_ik.h"
#include "src/overlays/actors/ovl_Demo_Im/z_demo_im.h"
#include "src/overlays/actors/ovl_Demo_Sa/z_demo_sa.h"
#include "src/overlays/actors/ovl_Door_Killer/z_door_killer.h"
#include "src/overlays/actors/ovl_Door_Warp1/z_door_warp1.h"
#include "src/overlays/actors/ovl_En_Am/z_en_am.h"
#include "src/overlays/actors/ovl_En_Ani/z_en_ani.h"
#include "src/overlays/actors/ovl_En_Anubice/z_en_anubice.h"
#include "src/overlays/actors/ovl_En_Arrow/z_en_arrow.h"
#include "src/overlays/actors/ovl_En_Attack_Niw/z_en_attack_niw.h"
#include "src/overlays/actors/ovl_En_Bb/z_en_bb.h"
#include "src/overlays/actors/ovl_En_Bigokuta/z_en_bigokuta.h"
#include "src/overlays/actors/ovl_En_Bili/z_en_bili.h"
#include "src/overlays/actors/ovl_En_Bird/z_en_bird.h"
#include "src/overlays/actors/ovl_En_Bom_Bowl_Man/z_en_bom_bowl_man.h"
#include "src/overlays/actors/ovl_En_Box/z_en_box.h"
#include "src/overlays/actors/ovl_En_Brob/z_en_brob.h"
#include "src/overlays/actors/ovl_En_Butte/z_en_butte.h"
#include "src/overlays/actors/ovl_En_Bw/z_en_bw.h"
#include "src/overlays/actors/ovl_En_Cow/z_en_cow.h"
#include "src/overlays/actors/ovl_En_Crow/z_en_crow.h"
#include "src/overlays/actors/ovl_En_Cs/z_en_cs.h"
#include "src/overlays/actors/ovl_En_Daiku/z_en_daiku.h"
#include "src/overlays/actors/ovl_En_Daiku_Kakariko/z_en_daiku_kakariko.h"
#include "src/overlays/actors/ovl_En_Dekubaba/z_en_dekubaba.h"
#include "src/overlays/actors/ovl_En_Dekunuts/z_en_dekunuts.h"
#include "src/overlays/actors/ovl_En_Dh/z_en_dh.h"
#include "src/overlays/actors/ovl_En_Dha/z_en_dha.h"
#include "src/overlays/actors/ovl_En_Diving_Game/z_en_diving_game.h"
#include "src/overlays/actors/ovl_En_Dns/z_en_dns.h"
#include "src/overlays/actors/ovl_En_Dnt_Jiji/z_en_dnt_jiji.h"
#include "src/overlays/actors/ovl_En_Dnt_Nomal/z_en_dnt_nomal.h"
#include "src/overlays/actors/ovl_En_Dodojr/z_en_dodojr.h"
#include "src/overlays/actors/ovl_En_Dodongo/z_en_dodongo.h"
#include "src/overlays/actors/ovl_En_Dog/z_en_dog.h"
#include "src/overlays/actors/ovl_En_Door/z_en_door.h"
#include "src/overlays/actors/ovl_En_Ds/z_en_ds.h"
#include "src/overlays/actors/ovl_En_Du/z_en_du.h"
#include "src/overlays/actors/ovl_En_Eiyer/z_en_eiyer.h"
#include "src/overlays/actors/ovl_En_Elf/z_en_elf.h"
#include "src/overlays/actors/ovl_En_Fd/z_en_fd.h"
#include "src/overlays/actors/ovl_En_Firefly/z_en_firefly.h"
#include "src/overlays/actors/ovl_En_Fish/z_en_fish.h"
#include "src/overlays/actors/ovl_En_Fr/z_en_fr.h"
#include "src/overlays/actors/ovl_En_Fu/z_en_fu.h"
#include "src/overlays/actors/ovl_En_Fw/z_en_fw.h"
#include "src/overlays/actors/ovl_En_Gb/z_en_gb.h"
#include "src/overlays/actors/ovl_En_Ge1/z_en_ge1.h"
#include "src/overlays/actors/ovl_En_Ge2/z_en_ge2.h"
#include "src/overlays/actors/ovl_En_Ge3/z_en_ge3.h"
#include "src/overlays/actors/ovl_En_GeldB/z_en_geldb.h"
#include "src/overlays/actors/ovl_En_GirlA/z_en_girla.h"
#include "src/overlays/actors/ovl_En_Gm/z_en_gm.h"
#include "src/overlays/actors/ovl_En_Go/z_en_go.h"
#include "src/overlays/actors/ovl_En_Go2/z_en_go2.h"
#include "src/overlays/actors/ovl_En_Goma/z_en_goma.h"
#include "src/overlays/actors/ovl_En_Guest/z_en_guest.h"
#include "src/overlays/actors/ovl_En_Heishi1/z_en_heishi1.h"
#include "src/overlays/actors/ovl_En_Heishi2/z_en_heishi2.h"
#include "src/overlays/actors/ovl_En_Heishi3/z_en_heishi3.h"
#include "src/overlays/actors/ovl_En_Heishi4/z_en_heishi4.h"
#include "src/overlays/actors/ovl_En_Hintnuts/z_en_hintnuts.h"
#include "src/overlays/actors/ovl_En_Hs/z_en_hs.h"
#include "src/overlays/actors/ovl_En_Hs2/z_en_hs2.h"
#include "src/overlays/actors/ovl_En_Hy/z_en_hy.h"
#include "src/overlays/actors/ovl_En_Ik/z_en_ik.h"
#include "src/overlays/actors/ovl_En_In/z_en_in.h"
#include "src/overlays/actors/ovl_En_Insect/z_en_insect.h"
#include "src/overlays/actors/ovl_En_Jj/z_en_jj.h"
#include "src/overlays/actors/ovl_En_Js/z_en_js.h"
#include "src/overlays/actors/ovl_En_Kakasi/z_en_kakasi.h"
#include "src/overlays/actors/ovl_En_Kakasi2/z_en_kakasi2.h"
#include "src/overlays/actors/ovl_En_Kakasi3/z_en_kakasi3.h"
#include "src/overlays/actors/ovl_En_Karebaba/z_en_karebaba.h"
#include "src/overlays/actors/ovl_En_Ko/z_en_ko.h"
#include "src/overlays/actors/ovl_En_Kz/z_en_kz.h"
#include "src/overlays/actors/ovl_En_Ma1/z_en_ma1.h"
#include "src/overlays/actors/ovl_En_Ma2/z_en_ma2.h"
#include "src/overlays/actors/ovl_En_Mb/z_en_mb.h"
#include "src/overlays/actors/ovl_En_Md/z_en_md.h"
#include "src/overlays/actors/ovl_En_Mk/z_en_mk.h"
#include "src/overlays/actors/ovl_En_Mm/z_en_mm.h"
#include "src/overlays/actors/ovl_En_Mm2/z_en_mm2.h"
#include "src/overlays/actors/ovl_En_Ms/z_en_ms.h"
#include "src/overlays/actors/ovl_En_Mu/z_en_mu.h"
#include "src/overlays/actors/ovl_En_Nb/z_en_nb.h"
#include "src/overlays/actors/ovl_En_Niw/z_en_niw.h"
#include "src/overlays/actors/ovl_En_Niw_Girl/z_en_niw_girl.h"
#include "src/overlays/actors/ovl_En_Niw_Lady/z_en_niw_lady.h"
#include "src/overlays/actors/ovl_En_Okuta/z_en_okuta.h"
#include "src/overlays/actors/ovl_En_Ossan/z_en_ossan.h"
#include "src/overlays/actors/ovl_En_Owl/z_en_owl.h"
#include "src/overlays/actors/ovl_En_Peehat/z_en_peehat.h"
#include "src/overlays/actors/ovl_En_Po_Desert/z_en_po_desert.h"
#include "src/overlays/actors/ovl_En_Po_Field/z_en_po_field.h"
#include "src/overlays/actors/ovl_En_Po_Relay/z_en_po_relay.h"
#include "src/overlays/actors/ovl_En_Po_Sisters/z_en_po_sisters.h"
#include "src/overlays/actors/ovl_En_Poh/z_en_poh.h"
#include "src/overlays/actors/ovl_En_Rd/z_en_rd.h"
#include "src/overlays/actors/ovl_En_Reeba/z_en_reeba.h"
#include "src/overlays/actors/ovl_En_Rl/z_en_rl.h"
#include "src/overlays/actors/ovl_En_Ru1/z_en_ru1.h"
#include "src/overlays/actors/ovl_En_Ru2/z_en_ru2.h"
#include "src/overlays/actors/ovl_En_Sa/z_en_sa.h"
#include "src/overlays/actors/ovl_En_Sb/z_en_sb.h"
#include "src/overlays/actors/ovl_En_Shopnuts/z_en_shopnuts.h"
#include "src/overlays/actors/ovl_En_Skb/z_en_skb.h"
#include "src/overlays/actors/ovl_En_Skj/z_en_skj.h"
#include "src/overlays/actors/ovl_En_Ssh/z_en_ssh.h"
#include "src/overlays/actors/ovl_En_St/z_en_st.h"
#include "src/overlays/actors/ovl_En_Sth/z_en_sth.h"
#include "src/overlays/actors/ovl_En_Sw/z_en_sw.h"
#include "src/overlays/actors/ovl_En_Syateki_Man/z_en_syateki_man.h"
#include "src/overlays/actors/ovl_En_Syateki_Niw/z_en_syateki_niw.h"
#include "src/overlays/actors/ovl_En_Ta/z_en_ta.h"
#include "src/overlays/actors/ovl_En_Takara_Man/z_en_takara_man.h"
#include "src/overlays/actors/ovl_En_Test/z_en_test.h"
#include "src/overlays/actors/ovl_En_Tg/z_en_tg.h"
#include "src/overlays/actors/ovl_En_Tite/z_en_tite.h"
#include "src/overlays/actors/ovl_En_Tk/z_en_tk.h"
#include "src/overlays/actors/ovl_En_Toryo/z_en_toryo.h"
#include "src/overlays/actors/ovl_En_Tr/z_en_tr.h"
#include "src/overlays/actors/ovl_En_Vali/z_en_vali.h"
#include "src/overlays/actors/ovl_En_Vm/z_en_vm.h"
#include "src/overlays/actors/ovl_En_Wallmas/z_en_wallmas.h"
#include "src/overlays/actors/ovl_En_Weiyer/z_en_weiyer.h"
#include "src/overlays/actors/ovl_En_Wf/z_en_wf.h"
#include "src/overlays/actors/ovl_En_Xc/z_en_xc.h"
#include "src/overlays/actors/ovl_En_Zf/z_en_zf.h"
#include "src/overlays/actors/ovl_En_Zl1/z_en_zl1.h"
#include "src/overlays/actors/ovl_En_Zl2/z_en_zl2.h"
#include "src/overlays/actors/ovl_En_Zl3/z_en_zl3.h"
#include "src/overlays/actors/ovl_En_Zl4/z_en_zl4.h"
#include "src/overlays/actors/ovl_En_Zo/z_en_zo.h"
#include "src/overlays/actors/ovl_Fishing/z_fishing.h"

const s16 gShadowActorIds[] = {
    ACTOR_BG_DY_YOSEIZO,
    ACTOR_BOSS_DODONGO,
    ACTOR_BOSS_FD,
    ACTOR_BOSS_FD2,
    ACTOR_BOSS_GANON,
    ACTOR_BOSS_GANON2,
    ACTOR_BOSS_GANONDROF,
    ACTOR_BOSS_GOMA,
    ACTOR_BOSS_SST,
    ACTOR_BOSS_TW,
    ACTOR_BOSS_VA,
    ACTOR_DEMO_DU,
    ACTOR_DEMO_EC,
    ACTOR_DEMO_GO,
    ACTOR_DEMO_IK,
    ACTOR_DEMO_IM,
    ACTOR_DEMO_SA,
    ACTOR_DOOR_KILLER,
    ACTOR_DOOR_WARP1,
    ACTOR_EN_AM,
    ACTOR_EN_ANI,
    ACTOR_EN_ANUBICE,
    ACTOR_EN_ARROW,
    ACTOR_EN_ATTACK_NIW,
    ACTOR_EN_BB,
    ACTOR_EN_BIGOKUTA,
    ACTOR_EN_BILI,
    ACTOR_EN_BIRD,
    ACTOR_EN_BOM_BOWL_MAN,
    ACTOR_EN_BOX,
    ACTOR_EN_BROB,
    ACTOR_EN_BUTTE,
    ACTOR_EN_BW,
    ACTOR_EN_COW,
    ACTOR_EN_CROW,
    ACTOR_EN_CS,
    ACTOR_EN_DAIKU,
    ACTOR_EN_DAIKU_KAKARIKO,
    ACTOR_EN_DEKUBABA,
    ACTOR_EN_DEKUNUTS,
    ACTOR_EN_DH,
    ACTOR_EN_DHA,
    ACTOR_EN_DIVING_GAME,
    ACTOR_EN_DNS,
    ACTOR_EN_DNT_JIJI,
    ACTOR_EN_DNT_NOMAL,
    ACTOR_EN_DODOJR,
    ACTOR_EN_DODONGO,
    ACTOR_EN_DOG,
    ACTOR_EN_DOOR,
    ACTOR_EN_DS,
    ACTOR_EN_DU,
    ACTOR_EN_EIYER,
    ACTOR_EN_ELF,
    ACTOR_EN_FD,
    ACTOR_EN_FIREFLY,
    ACTOR_EN_FISH,
    ACTOR_EN_FR,
    ACTOR_EN_FU,
    ACTOR_EN_FW,
    ACTOR_EN_GB,
    ACTOR_EN_GE1,
    ACTOR_EN_GE2,
    ACTOR_EN_GE3,
    ACTOR_EN_GELDB,
    ACTOR_EN_GIRLA,
    ACTOR_EN_GM,
    ACTOR_EN_GO,
    ACTOR_EN_GO2,
    ACTOR_EN_GOMA,
    ACTOR_EN_GUEST,
    ACTOR_EN_HEISHI1,
    ACTOR_EN_HEISHI2,
    ACTOR_EN_HEISHI3,
    ACTOR_EN_HEISHI4,
    ACTOR_EN_HINTNUTS,
    ACTOR_EN_HS,
    ACTOR_EN_HS2,
    ACTOR_EN_HY,
    ACTOR_EN_IK,
    ACTOR_EN_IN,
    ACTOR_EN_INSECT,
    ACTOR_EN_JJ,
    ACTOR_EN_JS,
    ACTOR_EN_KAKASI,
    ACTOR_EN_KAKASI2,
    ACTOR_EN_KAKASI3,
    ACTOR_EN_KAREBABA,
    ACTOR_EN_KO,
    ACTOR_EN_KZ,
    ACTOR_EN_MA1,
    ACTOR_EN_MA2,
    ACTOR_EN_MB,
    ACTOR_EN_MD,
    ACTOR_EN_MK,
    ACTOR_EN_MM,
    ACTOR_EN_MM2,
    ACTOR_EN_MS,
    ACTOR_EN_MU,
    ACTOR_EN_NB,
    ACTOR_EN_NIW,
    ACTOR_EN_NIW_GIRL,
    ACTOR_EN_NIW_LADY,
    ACTOR_EN_OKUTA,
    ACTOR_EN_OSSAN,
    ACTOR_EN_OWL,
    ACTOR_EN_PEEHAT,
    ACTOR_EN_PO_DESERT,
    ACTOR_EN_PO_FIELD,
    ACTOR_EN_PO_RELAY,
    ACTOR_EN_PO_SISTERS,
    ACTOR_EN_POH,
    ACTOR_EN_RD,
    ACTOR_EN_REEBA,
    ACTOR_EN_RL,
    ACTOR_EN_RU1,
    ACTOR_EN_RU2,
    ACTOR_EN_SA,
    ACTOR_EN_SB,
    ACTOR_EN_SHOPNUTS,
    ACTOR_EN_SKB,
    ACTOR_EN_SKJ,
    ACTOR_EN_SSH,
    ACTOR_EN_ST,
    ACTOR_EN_STH,
    ACTOR_EN_SW,
    ACTOR_EN_SYATEKI_MAN,
    ACTOR_EN_SYATEKI_NIW,
    ACTOR_EN_TA,
    ACTOR_EN_TAKARA_MAN,
    ACTOR_EN_TEST,
    ACTOR_EN_TG,
    ACTOR_EN_TITE,
    ACTOR_EN_TK,
    ACTOR_EN_TORYO,
    ACTOR_EN_TR,
    ACTOR_EN_VALI,
    ACTOR_EN_VM,
    ACTOR_EN_WALLMAS,
    ACTOR_EN_WEIYER,
    ACTOR_EN_WF,
    ACTOR_EN_XC,
    ACTOR_EN_ZF,
    ACTOR_EN_ZL1,
    ACTOR_EN_ZL2,
    ACTOR_EN_ZL3,
    ACTOR_EN_ZL4,
    ACTOR_EN_ZO,
    ACTOR_FISHING,
};
const u32 gShadowAnimOffsets[] = {
    offsetof(BgDyYoseizo, skelAnime),
    offsetof(BossDodongo, skelAnime),
    offsetof(BossFd, skelAnimeHead),
    offsetof(BossFd2, skelAnime),
    offsetof(BossGanon, skelAnime),
    offsetof(BossGanon2, skelAnime),
    offsetof(BossGanondrof, skelAnime),
    offsetof(BossGoma, skelanime),
    offsetof(BossSst, skelAnime),
    offsetof(BossTw, skelAnime),
    offsetof(BossVa, skelAnime),
    offsetof(DemoDu, skelAnime),
    offsetof(DemoEc, skelAnime),
    offsetof(DemoGo, skelAnime),
    offsetof(DemoIk, skelAnime),
    offsetof(DemoIm, skelAnime),
    offsetof(DemoSa, skelAnime),
    offsetof(DoorKiller, skelAnime),
    offsetof(DoorWarp1, skelAnime),
    offsetof(EnAm, skelAnime),
    offsetof(EnAni, skelAnime),
    offsetof(EnAnubice, skelAnime),
    offsetof(EnArrow, skelAnime),
    offsetof(EnAttackNiw, skelAnime),
    offsetof(EnBb, skelAnime),
    offsetof(EnBigokuta, skelAnime),
    offsetof(EnBili, skelAnime),
    offsetof(EnBird, skelAnime),
    offsetof(EnBomBowlMan, skelAnime),
    offsetof(EnBox, skelanime),
    offsetof(EnBrob, skelAnime),
    offsetof(EnButte, skelAnime),
    offsetof(EnBw, skelAnime),
    offsetof(EnCow, skelAnime),
    offsetof(EnCrow, skelAnime),
    offsetof(EnCs, skelAnime),
    offsetof(EnDaiku, skelAnime),
    offsetof(EnDaikuKakariko, skelAnime),
    offsetof(EnDekubaba, skelAnime),
    offsetof(EnDekunuts, skelAnime),
    offsetof(EnDh, skelAnime),
    offsetof(EnDha, skelAnime),
    offsetof(EnDivingGame, skelAnime),
    offsetof(EnDns, skelAnime),
    offsetof(EnDntJiji, skelAnime),
    offsetof(EnDntNomal, skelAnime),
    offsetof(EnDodojr, skelAnime),
    offsetof(EnDodongo, skelAnime),
    offsetof(EnDog, skelAnime),
    offsetof(EnDoor, skelAnime),
    offsetof(EnDs, skelAnime),
    offsetof(EnDu, skelAnime),
    offsetof(EnEiyer, skelanime),
    offsetof(EnElf, skelAnime),
    offsetof(EnFd, skelAnime),
    offsetof(EnFirefly, skelAnime),
    offsetof(EnFish, skelAnime),
    offsetof(EnFr, skelAnime),
    offsetof(EnFu, skelanime),
    offsetof(EnFw, skelAnime),
    offsetof(EnGb, skelAnime),
    offsetof(EnGe1, skelAnime),
    offsetof(EnGe2, skelAnime),
    offsetof(EnGe3, skelAnime),
    offsetof(EnGeldB, skelAnime),
    offsetof(EnGirlA, skelAnime),
    offsetof(EnGm, skelAnime),
    offsetof(EnGo, skelAnime),
    offsetof(EnGo2, skelAnime),
    offsetof(EnGoma, skelanime),
    offsetof(EnGuest, skelAnime),
    offsetof(EnHeishi1, skelAnime),
    offsetof(EnHeishi2, skelAnime),
    offsetof(EnHeishi3, skelAnime),
    offsetof(EnHeishi4, skelAnime),
    offsetof(EnHintnuts, skelAnime),
    offsetof(EnHs, skelAnime),
    offsetof(EnHs2, skelAnime),
    offsetof(EnHy, skelAnime),
    offsetof(EnIk, skelAnime),
    offsetof(EnIn, skelAnime),
    offsetof(EnInsect, skelAnime),
    offsetof(EnJj, skelAnime),
    offsetof(EnJs, skelAnime),
    offsetof(EnKakasi, skelanime),
    offsetof(EnKakasi2, skelAnime),
    offsetof(EnKakasi3, skelAnime),
    offsetof(EnKarebaba, skelAnime),
    offsetof(EnKo, skelAnime),
    offsetof(EnKz, skelanime),
    offsetof(EnMa1, skelAnime),
    offsetof(EnMa2, skelAnime),
    offsetof(EnMb, skelAnime),
    offsetof(EnMd, skelAnime),
    offsetof(EnMk, skelAnime),
    offsetof(EnMm, skelAnime),
    offsetof(EnMm2, skelAnime),
    offsetof(EnMs, skelAnime),
    offsetof(EnMu, skelAnime),
    offsetof(EnNb, skelAnime),
    offsetof(EnNiw, skelAnime),
    offsetof(EnNiwGirl, skelAnime),
    offsetof(EnNiwLady, skelAnime),
    offsetof(EnOkuta, skelAnime),
    offsetof(EnOssan, skelAnime),
    offsetof(EnOwl, skelAnime),
    offsetof(EnPeehat, skelAnime),
    offsetof(EnPoDesert, skelAnime),
    offsetof(EnPoField, skelAnime),
    offsetof(EnPoRelay, skelAnime),
    offsetof(EnPoSisters, skelAnime),
    offsetof(EnPoh, skelAnime),
    offsetof(EnRd, skelAnime),
    offsetof(EnReeba, skelanime),
    offsetof(EnRl, skelAnime),
    offsetof(EnRu1, skelAnime),
    offsetof(EnRu2, skelAnime),
    offsetof(EnSa, skelAnime),
    offsetof(EnSb, skelAnime),
    offsetof(EnShopnuts, skelAnime),
    offsetof(EnSkb, skelAnime),
    offsetof(EnSkj, skelAnime),
    offsetof(EnSsh, skelAnime),
    offsetof(EnSt, skelAnime),
    offsetof(EnSth, skelAnime),
    offsetof(EnSw, skelAnime),
    offsetof(EnSyatekiMan, skelAnime),
    offsetof(EnSyatekiNiw, skelAnime),
    offsetof(EnTa, skelAnime),
    offsetof(EnTakaraMan, skelAnime),
    offsetof(EnTest, skelAnime),
    offsetof(EnTg, skelAnime),
    offsetof(EnTite, skelAnime),
    offsetof(EnTk, skelAnime),
    offsetof(EnToryo, skelAnime),
    offsetof(EnTr, skelAnime),
    offsetof(EnVali, skelAnime),
    offsetof(EnVm, skelAnime),
    offsetof(EnWallmas, skelAnime),
    offsetof(EnWeiyer, skelAnime),
    offsetof(EnWf, skelAnime),
    offsetof(EnXc, skelAnime),
    offsetof(EnZf, skelAnime),
    offsetof(EnZl1, skelAnime),
    offsetof(EnZl2, skelAnime),
    offsetof(EnZl3, skelAnime),
    offsetof(EnZl4, skelAnime),
    offsetof(EnZo, skelAnime),
    offsetof(Fishing, skelAnime),
};
const s32 gShadowActorCount = sizeof(gShadowActorIds) / sizeof(gShadowActorIds[0]);
