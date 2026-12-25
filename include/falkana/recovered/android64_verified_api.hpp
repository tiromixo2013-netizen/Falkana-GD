#pragma once
#include <cstdint>
#include <cstddef>

// Generated only from unique exact Broma/Ghidra parameter-type matches.
// ELF VAs are offsets in the original library, not callable process addresses.
// This header declares ABI prototypes only; it does not implement methods or class layouts.
namespace falkana::recovered::android64 {
struct CheckpointGameObject;
struct EffectGameObject;
struct EndLevelLayer;
struct GJBaseGameLayer;
struct GameManager;
struct GameObject;
struct LevelSettingsObject;
struct PlayLayer;
struct PlayerCheckpoint;
struct PlayerObject;

using CheckpointGameObject_init_0f43be09_fn = bool (*)(CheckpointGameObject*);
inline constexpr std::uintptr_t CheckpointGameObject_init_0f43be09_elf_va = 0x0075b560u;

using CheckpointGameObject_resetObject_9ab0ddde_fn = void (*)(CheckpointGameObject*);
inline constexpr std::uintptr_t CheckpointGameObject_resetObject_9ab0ddde_elf_va = 0x00767010u;

using CheckpointGameObject_triggerActivated_70c69a05_fn = void (*)(CheckpointGameObject*, float);
inline constexpr std::uintptr_t CheckpointGameObject_triggerActivated_70c69a05_elf_va = 0x007669d4u;

using CheckpointGameObject_restoreObject_0552bd5a_fn = void (*)(CheckpointGameObject*);
inline constexpr std::uintptr_t CheckpointGameObject_restoreObject_0552bd5a_elf_va = 0x00767060u;

using CheckpointGameObject_resetCheckpoint_64a05a2c_fn = void (*)(CheckpointGameObject*);
inline constexpr std::uintptr_t CheckpointGameObject_resetCheckpoint_64a05a2c_elf_va = 0x00767008u;

using CheckpointGameObject_updateCheckpointSpriteVisibility_2301365c_fn = void (*)(CheckpointGameObject*);
inline constexpr std::uintptr_t CheckpointGameObject_updateCheckpointSpriteVisibility_2301365c_elf_va = 0x0076683cu;

using EffectGameObject_firstSetup_1fbb9ac1_fn = void (*)(EffectGameObject*);
inline constexpr std::uintptr_t EffectGameObject_firstSetup_1fbb9ac1_elf_va = 0x007497dcu;

using EffectGameObject_customSetup_fa3eefc0_fn = void (*)(EffectGameObject*);
inline constexpr std::uintptr_t EffectGameObject_customSetup_fa3eefc0_elf_va = 0x0075e97cu;

using EffectGameObject_setRScaleX_6caadd4e_fn = void (*)(EffectGameObject*, float);
inline constexpr std::uintptr_t EffectGameObject_setRScaleX_6caadd4e_elf_va = 0x0074b1d0u;

using EffectGameObject_setRScaleY_fb2c7d9b_fn = void (*)(EffectGameObject*, float);
inline constexpr std::uintptr_t EffectGameObject_setRScaleY_fb2c7d9b_elf_va = 0x0074b1e0u;

using EffectGameObject_triggerActivated_2f36309f_fn = void (*)(EffectGameObject*, float);
inline constexpr std::uintptr_t EffectGameObject_triggerActivated_2f36309f_elf_va = 0x0074b204u;

using EffectGameObject_restoreObject_7b408212_fn = void (*)(EffectGameObject*);
inline constexpr std::uintptr_t EffectGameObject_restoreObject_7b408212_elf_va = 0x0074b1f0u;

using EffectGameObject_spawnXPosition_1b336d03_fn = float (*)(EffectGameObject*);
inline constexpr std::uintptr_t EffectGameObject_spawnXPosition_1b336d03_elf_va = 0x0074b368u;

using EffectGameObject_canReverse_e0e49b0f_fn = bool (*)(EffectGameObject*);
inline constexpr std::uintptr_t EffectGameObject_canReverse_e0e49b0f_elf_va = 0x00749808u;

using EffectGameObject_canBeOrdered_d5c1a126_fn = bool (*)(EffectGameObject*);
inline constexpr std::uintptr_t EffectGameObject_canBeOrdered_d5c1a126_elf_va = 0x007498a0u;

using EffectGameObject_stateSensitiveOff_0e2ed495_fn = void (*)(EffectGameObject*, GJBaseGameLayer*);
inline constexpr std::uintptr_t EffectGameObject_stateSensitiveOff_0e2ed495_elf_va = 0x00749954u;

using EffectGameObject_canSpawnTriggers_92e6c77c_fn = bool (*)(EffectGameObject*);
inline constexpr std::uintptr_t EffectGameObject_canSpawnTriggers_92e6c77c_elf_va = 0x0075e8b4u;

using EffectGameObject_getTargetColorIndex_284e7f3f_fn = int (*)(EffectGameObject*);
inline constexpr std::uintptr_t EffectGameObject_getTargetColorIndex_284e7f3f_elf_va = 0x0075e530u;

using EffectGameObject_hasSpawnTargetID_b7251893_fn = bool (*)(EffectGameObject*, int);
inline constexpr std::uintptr_t EffectGameObject_hasSpawnTargetID_b7251893_elf_va = 0x00762364u;

using EffectGameObject_playTriggerEffect_7fe47b69_fn = void (*)(EffectGameObject*);
inline constexpr std::uintptr_t EffectGameObject_playTriggerEffect_7fe47b69_elf_va = 0x0075bdf4u;

using EffectGameObject_resetSpawnTrigger_f1c58c10_fn = void (*)(EffectGameObject*);
inline constexpr std::uintptr_t EffectGameObject_resetSpawnTrigger_f1c58c10_elf_va = 0x0075e774u;

using EffectGameObject_setTargetID_9bb01ba2_fn = void (*)(EffectGameObject*, int);
inline constexpr std::uintptr_t EffectGameObject_setTargetID_9bb01ba2_elf_va = 0x0075c050u;

using EffectGameObject_setTargetID2_659f4ce2_fn = void (*)(EffectGameObject*, int);
inline constexpr std::uintptr_t EffectGameObject_setTargetID2_659f4ce2_elf_va = 0x0075c0d8u;

using EffectGameObject_triggerEffectFinished_bd4665fa_fn = void (*)(EffectGameObject*);
inline constexpr std::uintptr_t EffectGameObject_triggerEffectFinished_bd4665fa_elf_va = 0x007497d4u;

using EffectGameObject_updateInteractiveHover_99964ab6_fn = void (*)(EffectGameObject*, float);
inline constexpr std::uintptr_t EffectGameObject_updateInteractiveHover_99964ab6_elf_va = 0x0075e644u;

using EffectGameObject_updateSpecialColor_e5fba220_fn = void (*)(EffectGameObject*);
inline constexpr std::uintptr_t EffectGameObject_updateSpecialColor_e5fba220_elf_va = 0x0075e598u;

using EffectGameObject_updateSpeedModType_c65c5ec7_fn = void (*)(EffectGameObject*);
inline constexpr std::uintptr_t EffectGameObject_updateSpeedModType_c65c5ec7_elf_va = 0x0075e7acu;

using EndLevelLayer_init_15f3bc7a_fn = bool (*)(EndLevelLayer*, PlayLayer*);
inline constexpr std::uintptr_t EndLevelLayer_init_15f3bc7a_elf_va = 0x007d3754u;

using GameManager_init_a87ac946_fn = bool (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_init_a87ac946_elf_va = 0x005f1e20u;

using GameManager_firstLoad_a43aba12_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_firstLoad_a43aba12_elf_va = 0x005f0838u;

using GameManager_accountStatusChanged_ce96fd35_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_accountStatusChanged_ce96fd35_elf_va = 0x005eda08u;

using GameManager_addDuplicateLastFrame_f9f91365_fn = void (*)(GameManager*, int);
inline constexpr std::uintptr_t GameManager_addDuplicateLastFrame_f9f91365_elf_va = 0x009be870u;

using GameManager_applicationWillEnterForeground_0fb202b3_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_applicationWillEnterForeground_0fb202b3_elf_va = 0x005f3da0u;

using GameManager_calculateBaseKeyForIcons_963145b3_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_calculateBaseKeyForIcons_963145b3_elf_va = 0x005f1c8cu;

using GameManager_checkUsedIcons_31a77eac_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_checkUsedIcons_31a77eac_elf_va = 0x005f2e20u;

using GameManager_clearGJLog_323c7397_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_clearGJLog_323c7397_elf_va = 0x005edc80u;

using GameManager_colorForPos_0f558fff_fn = int (*)(GameManager*, int);
inline constexpr std::uintptr_t GameManager_colorForPos_0f558fff_elf_va = 0x005eac4cu;

using GameManager_defaultFrameForAnimation_e04c739a_fn = int (*)(GameManager*, int);
inline constexpr std::uintptr_t GameManager_defaultFrameForAnimation_e04c739a_elf_va = 0x009becb8u;

using GameManager_didExitPlayscene_80801b94_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_didExitPlayscene_80801b94_elf_va = 0x005f0fe4u;

using GameManager_doQuickSave_a93e3bfb_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_doQuickSave_a93e3bfb_elf_va = 0x005ee38cu;

using GameManager_fadeInMenuMusic_4885be80_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_fadeInMenuMusic_4885be80_elf_va = 0x005f004cu;

using GameManager_finishedLoadingGAsync_9f8547c4_fn = void (*)(GameManager*, int);
inline constexpr std::uintptr_t GameManager_finishedLoadingGAsync_9f8547c4_elf_va = 0x005ec484u;

using GameManager_finishedLoadingMGAsync_ab901491_fn = void (*)(GameManager*, int);
inline constexpr std::uintptr_t GameManager_finishedLoadingMGAsync_ab901491_elf_va = 0x005ec128u;

using GameManager_followTwitch_826663e8_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_followTwitch_826663e8_elf_va = 0x005eb448u;

using GameManager_followTwitter_71434496_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_followTwitter_71434496_elf_va = 0x005eb2f8u;

using GameManager_framesForAnimation_fb1dec12_fn = int (*)(GameManager*, int);
inline constexpr std::uintptr_t GameManager_framesForAnimation_fb1dec12_elf_va = 0x009be840u;

using GameManager_frameTimeForAnimation_1ce486c2_fn = float (*)(GameManager*, int);
inline constexpr std::uintptr_t GameManager_frameTimeForAnimation_1ce486c2_elf_va = 0x009bebd4u;

using GameManager_getIconRequestID_a23c3588_fn = int (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_getIconRequestID_a23c3588_elf_va = 0x005ebb34u;

using GameManager_getNextUniqueObjectKey_283f0faa_fn = int (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_getNextUniqueObjectKey_283f0faa_elf_va = 0x005ed734u;

using GameManager_getNextUsedKey_edec80aa_fn = int (*)(GameManager*, int, bool);
inline constexpr std::uintptr_t GameManager_getNextUsedKey_edec80aa_elf_va = 0x005ed908u;

using GameManager_groundHasSecondaryColor_5cc8215b_fn = bool (*)(GameManager*, int);
inline constexpr std::uintptr_t GameManager_groundHasSecondaryColor_5cc8215b_elf_va = 0x005ec250u;

using GameManager_isIconLoaded_3e757b30_fn = bool (*)(GameManager*, int, int);
inline constexpr std::uintptr_t GameManager_isIconLoaded_3e757b30_elf_va = 0x005f1a64u;

using GameManager_joinDiscord_a77b93d6_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_joinDiscord_a77b93d6_elf_va = 0x005eb4f0u;

using GameManager_joinReddit_0254eea7_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_joinReddit_0254eea7_elf_va = 0x005eb598u;

using GameManager_keyForIcon_82a3f026_fn = int (*)(GameManager*, int, int);
inline constexpr std::uintptr_t GameManager_keyForIcon_82a3f026_elf_va = 0x005eba64u;

using GameManager_likeFacebook_b227ec81_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_likeFacebook_b227ec81_elf_va = 0x005eb250u;

using GameManager_loadBackground_bc7fae32_fn = void (*)(GameManager*, int);
inline constexpr std::uintptr_t GameManager_loadBackground_bc7fae32_elf_va = 0x005ebe14u;

using GameManager_loadBackgroundAsync_ffca4b1f_fn = void (*)(GameManager*, int);
inline constexpr std::uintptr_t GameManager_loadBackgroundAsync_ffca4b1f_elf_va = 0x005ebeb4u;

using GameManager_loadDeathEffect_3828bd21_fn = void (*)(GameManager*, int);
inline constexpr std::uintptr_t GameManager_loadDeathEffect_3828bd21_elf_va = 0x005ebc9cu;

using GameManager_loadDPadLayout_9b174aec_fn = void (*)(GameManager*, int, bool);
inline constexpr std::uintptr_t GameManager_loadDPadLayout_9b174aec_elf_va = 0x005f024cu;

using GameManager_loadFont_1356a362_fn = void (*)(GameManager*, int);
inline constexpr std::uintptr_t GameManager_loadFont_1356a362_elf_va = 0x005ebb48u;

using GameManager_loadGround_88bfbb7d_fn = void (*)(GameManager*, int);
inline constexpr std::uintptr_t GameManager_loadGround_88bfbb7d_elf_va = 0x005ec260u;

using GameManager_loadGroundAsync_4c8ed140_fn = void (*)(GameManager*, int);
inline constexpr std::uintptr_t GameManager_loadGroundAsync_4c8ed140_elf_va = 0x005ec37cu;

using GameManager_loadMiddleground_f072ea08_fn = void (*)(GameManager*, int);
inline constexpr std::uintptr_t GameManager_loadMiddleground_f072ea08_elf_va = 0x005ebf4cu;

using GameManager_loadMiddlegroundAsync_81758612_fn = void (*)(GameManager*, int);
inline constexpr std::uintptr_t GameManager_loadMiddlegroundAsync_81758612_elf_va = 0x005ec044u;

using GameManager_logLoadedIconInfo_ee45a1b3_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_logLoadedIconInfo_ee45a1b3_elf_va = 0x005f1b68u;

using GameManager_openEditorGuide_84fb7cc1_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_openEditorGuide_84fb7cc1_elf_va = 0x005eb640u;

using GameManager_prepareDPadSettings_cfc67f8e_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_prepareDPadSettings_cfc67f8e_elf_va = 0x005edc88u;

using GameManager_queueReloadMenu_b98fb41b_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_queueReloadMenu_b98fb41b_elf_va = 0x005ee41cu;

using GameManager_rateGame_8cefcc61_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_rateGame_8cefcc61_elf_va = 0x005eb218u;

using GameManager_reloadAllStep2_9d12eb5a_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_reloadAllStep2_9d12eb5a_elf_va = 0x005eed2cu;

using GameManager_reloadAllStep3_3b3ef31f_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_reloadAllStep3_3b3ef31f_elf_va = 0x005e8018u;

using GameManager_reloadAllStep4_1ba32e06_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_reloadAllStep4_1ba32e06_elf_va = 0x005e7ebcu;

using GameManager_reloadAllStep5_4a3f3631_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_reloadAllStep5_4a3f3631_elf_va = 0x005e80dcu;

using GameManager_removeIconDelegate_42480688_fn = void (*)(GameManager*, int);
inline constexpr std::uintptr_t GameManager_removeIconDelegate_42480688_elf_va = 0x005eb98cu;

using GameManager_reorderKey_e33a8ed2_fn = int (*)(GameManager*, int, bool);
inline constexpr std::uintptr_t GameManager_reorderKey_e33a8ed2_elf_va = 0x005ed9bcu;

using GameManager_reportPercentageForLevel_0795ddf2_fn = void (*)(GameManager*, int, int, bool);
inline constexpr std::uintptr_t GameManager_reportPercentageForLevel_0795ddf2_elf_va = 0x005f3880u;

using GameManager_resetAdTimer_624edec9_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_resetAdTimer_624edec9_elf_va = 0x005eadb8u;

using GameManager_resetAllIcons_15e496ae_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_resetAllIcons_15e496ae_elf_va = 0x005eda18u;

using GameManager_resetCoinUnlocks_860adf51_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_resetCoinUnlocks_860adf51_elf_va = 0x005f4464u;

using GameManager_resetDPadSettings_5f2337c5_fn = void (*)(GameManager*, bool);
inline constexpr std::uintptr_t GameManager_resetDPadSettings_5f2337c5_elf_va = 0x005ee048u;

using GameManager_resumeAudioDelayed_d5a71c34_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_resumeAudioDelayed_d5a71c34_elf_va = 0x005eaff4u;

using GameManager_rewardedVideoHidden_01ff8eff_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_rewardedVideoHidden_01ff8eff_elf_va = 0x005e83d0u;

using GameManager_rewardedVideoHiddenDelayed_e3bf019d_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_rewardedVideoHiddenDelayed_e3bf019d_elf_va = 0x005eb134u;

using GameManager_saveAdTimer_10c31d58_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_saveAdTimer_10c31d58_elf_va = 0x005eadd8u;

using GameManager_saveDPadLayout_9806b27a_fn = void (*)(GameManager*, int, bool);
inline constexpr std::uintptr_t GameManager_saveDPadLayout_9806b27a_elf_va = 0x005ffad4u;

using GameManager_setupGameAnimations_72348463_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_setupGameAnimations_72348463_elf_va = 0x009b3f54u;

using GameManager_shortenAdTimer_b8bff362_fn = void (*)(GameManager*, float);
inline constexpr std::uintptr_t GameManager_shortenAdTimer_b8bff362_elf_va = 0x005eadc4u;

using GameManager_startUpdate_949d8108_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_startUpdate_949d8108_elf_va = 0x005e8988u;

using GameManager_subYouTube_ce1ddb44_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_subYouTube_ce1ddb44_elf_va = 0x005eb3a0u;

using GameManager_switchCustomObjects_d0308a37_fn = void (*)(GameManager*, int, int);
inline constexpr std::uintptr_t GameManager_switchCustomObjects_d0308a37_elf_va = 0x005ed2d0u;

using GameManager_syncPlatformAchievements_78a09d39_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_syncPlatformAchievements_78a09d39_elf_va = 0x005eb670u;

using GameManager_tryCacheAd_af5c9ec9_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_tryCacheAd_af5c9ec9_elf_va = 0x005eae58u;

using GameManager_unloadBackground_5e4abc02_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_unloadBackground_5e4abc02_elf_va = 0x005ebd78u;

using GameManager_unloadIcon_ec14b9d0_fn = void (*)(GameManager*, int, int, int);
inline constexpr std::uintptr_t GameManager_unloadIcon_ec14b9d0_elf_va = 0x005fc2d4u;

using GameManager_unloadIcons_82ec15f4_fn = void (*)(GameManager*, int);
inline constexpr std::uintptr_t GameManager_unloadIcons_82ec15f4_elf_va = 0x005fce2cu;

using GameManager_updateCustomFPS_50242ab2_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_updateCustomFPS_50242ab2_elf_va = 0x005f1340u;

using GameManager_updateMusic_a24070ee_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_updateMusic_a24070ee_elf_va = 0x005eb1d4u;

using GameManager_verifyAchievementUnlocks_178ee459_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_verifyAchievementUnlocks_178ee459_elf_va = 0x005f3ff8u;

using GameManager_verifyCoinUnlocks_cc9734b7_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_verifyCoinUnlocks_cc9734b7_elf_va = 0x005f50acu;

using GameManager_videoAdHidden_d6d07b33_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_videoAdHidden_d6d07b33_elf_va = 0x005eafc4u;

using GameManager_videoAdShowed_e1465dee_fn = void (*)(GameManager*);
inline constexpr std::uintptr_t GameManager_videoAdShowed_e1465dee_elf_va = 0x005eaf70u;

using GameObject_setScaleX_4d78258a_fn = void (*)(GameObject*, float);
inline constexpr std::uintptr_t GameObject_setScaleX_4d78258a_elf_va = 0x00640ec0u;

using GameObject_setScaleY_2046efb5_fn = void (*)(GameObject*, float);
inline constexpr std::uintptr_t GameObject_setScaleY_2046efb5_elf_va = 0x00640f50u;

using GameObject_setScale_0014482f_fn = void (*)(GameObject*, float);
inline constexpr std::uintptr_t GameObject_setScale_0014482f_elf_va = 0x00640fe0u;

using GameObject_setVisible_93a21a9f_fn = void (*)(GameObject*, bool);
inline constexpr std::uintptr_t GameObject_setVisible_93a21a9f_elf_va = 0x00641070u;

using GameObject_setRotation_dcfdcc15_fn = void (*)(GameObject*, float);
inline constexpr std::uintptr_t GameObject_setRotation_dcfdcc15_elf_va = 0x00640db0u;

using GameObject_setRotationX_aa782e8a_fn = void (*)(GameObject*, float);
inline constexpr std::uintptr_t GameObject_setRotationX_aa782e8a_elf_va = 0x00641944u;

using GameObject_setRotationY_3449b2fc_fn = void (*)(GameObject*, float);
inline constexpr std::uintptr_t GameObject_setRotationY_3449b2fc_elf_va = 0x00641a5cu;

using GameObject_setFlipX_cf595aa9_fn = void (*)(GameObject*, bool);
inline constexpr std::uintptr_t GameObject_setFlipX_cf595aa9_elf_va = 0x006415e4u;

using GameObject_setFlipY_66569f1f_fn = void (*)(GameObject*, bool);
inline constexpr std::uintptr_t GameObject_setFlipY_66569f1f_elf_va = 0x00641630u;

using GameObject_customSetup_03a93a91_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_customSetup_03a93a91_elf_va = 0x0064df3cu;

using GameObject_addMainSpriteToParent_70ae19dc_fn = void (*)(GameObject*, bool);
inline constexpr std::uintptr_t GameObject_addMainSpriteToParent_70ae19dc_elf_va = 0x006465f0u;

using GameObject_resetObject_69adb1cd_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_resetObject_69adb1cd_elf_va = 0x00647034u;

using GameObject_activateObject_37e7da42_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_activateObject_37e7da42_elf_va = 0x006468fcu;

using GameObject_deactivateObject_f5500888_fn = void (*)(GameObject*, bool);
inline constexpr std::uintptr_t GameObject_deactivateObject_f5500888_elf_va = 0x006414e8u;

using GameObject_updateStartValues_68de3f91_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_updateStartValues_68de3f91_elf_va = 0x00642ea4u;

using GameObject_claimParticle_e022051e_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_claimParticle_e022051e_elf_va = 0x006460bcu;

using GameObject_unclaimParticle_ab4f6db2_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_unclaimParticle_ab4f6db2_elf_va = 0x00641204u;

using GameObject_isFlipX_2f2c2799_fn = bool (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_isFlipX_2f2c2799_elf_va = 0x00640394u;

using GameObject_isFlipY_acca5e34_fn = bool (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_isFlipY_acca5e34_elf_va = 0x0064039cu;

using GameObject_setRScaleX_9a0023b6_fn = void (*)(GameObject*, float);
inline constexpr std::uintptr_t GameObject_setRScaleX_9a0023b6_elf_va = 0x006403a4u;

using GameObject_setRScaleY_f88ed97f_fn = void (*)(GameObject*, float);
inline constexpr std::uintptr_t GameObject_setRScaleY_f88ed97f_elf_va = 0x006403ecu;

using GameObject_setRScale_0a93795f_fn = void (*)(GameObject*, float);
inline constexpr std::uintptr_t GameObject_setRScale_0a93795f_elf_va = 0x00640434u;

using GameObject_getRScaleX_e496a2b3_fn = float (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_getRScaleX_e496a2b3_elf_va = 0x0064047cu;

using GameObject_getRScaleY_110695c1_fn = float (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_getRScaleY_110695c1_elf_va = 0x006404c8u;

using GameObject_setRRotation_02b23e99_fn = void (*)(GameObject*, float);
inline constexpr std::uintptr_t GameObject_setRRotation_02b23e99_elf_va = 0x00640304u;

using GameObject_restoreObject_e2370706_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_restoreObject_e2370706_elf_va = 0x00640518u;

using GameObject_updateOrientedBox_5f1f0294_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_updateOrientedBox_5f1f0294_elf_va = 0x00647fdcu;

using GameObject_getObjectRotation_ade6ba6d_fn = float (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_getObjectRotation_ade6ba6d_elf_va = 0x00640984u;

using GameObject_addToGroup_b3828dce_fn = int (*)(GameObject*, int);
inline constexpr std::uintptr_t GameObject_addToGroup_b3828dce_elf_va = 0x00646ab8u;

using GameObject_removeFromGroup_803ec30d_fn = void (*)(GameObject*, int);
inline constexpr std::uintptr_t GameObject_removeFromGroup_803ec30d_elf_va = 0x00640540u;

using GameObject_saveActiveColors_bc473e02_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_saveActiveColors_bc473e02_elf_va = 0x0064aab8u;

using GameObject_spawnXPosition_5125fad7_fn = float (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_spawnXPosition_5125fad7_elf_va = 0x006207f8u;

using GameObject_getObjectRectDirty_bb7a80c1_fn = bool (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_getObjectRectDirty_bb7a80c1_elf_va = 0x00620874u;

using GameObject_setObjectRectDirty_d27a6e63_fn = void (*)(GameObject*, bool);
inline constexpr std::uintptr_t GameObject_setObjectRectDirty_d27a6e63_elf_va = 0x0062087cu;

using GameObject_getOrientedRectDirty_ac88aea2_fn = bool (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_getOrientedRectDirty_ac88aea2_elf_va = 0x00620884u;

using GameObject_setOrientedRectDirty_2449aeb9_fn = void (*)(GameObject*, bool);
inline constexpr std::uintptr_t GameObject_setOrientedRectDirty_2449aeb9_elf_va = 0x0062088cu;

using GameObject_addColorSpriteToParent_f116eb61_fn = void (*)(GameObject*, bool);
inline constexpr std::uintptr_t GameObject_addColorSpriteToParent_f116eb61_elf_va = 0x00646700u;

using GameObject_addColorSpriteToSelf_a6bd4991_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_addColorSpriteToSelf_a6bd4991_elf_va = 0x00645b20u;

using GameObject_addEmptyGlow_1685cf77_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_addEmptyGlow_1685cf77_elf_va = 0x00642a20u;

using GameObject_addNewSlope01_7df222d5_fn = void (*)(GameObject*, bool);
inline constexpr std::uintptr_t GameObject_addNewSlope01_7df222d5_elf_va = 0x0064b774u;

using GameObject_addNewSlope01Glow_3a801590_fn = void (*)(GameObject*, bool);
inline constexpr std::uintptr_t GameObject_addNewSlope01Glow_3a801590_elf_va = 0x0064b8b4u;

using GameObject_addNewSlope02_94dd199f_fn = void (*)(GameObject*, bool);
inline constexpr std::uintptr_t GameObject_addNewSlope02_94dd199f_elf_va = 0x0064babcu;

using GameObject_addNewSlope02Glow_02d7bdc6_fn = void (*)(GameObject*, bool);
inline constexpr std::uintptr_t GameObject_addNewSlope02Glow_02d7bdc6_elf_va = 0x0064bbfcu;

using GameObject_addRotation_ff06ec23_fn = void (*)(GameObject*, float);
inline constexpr std::uintptr_t GameObject_addRotation_ff06ec23_elf_va = 0x00644184u;

using GameObject_addRotation_18f5f800_fn = void (*)(GameObject*, float, float);
inline constexpr std::uintptr_t GameObject_addRotation_18f5f800_elf_va = 0x00644220u;

using GameObject_addToColorGroup_f2162f97_fn = void (*)(GameObject*, int);
inline constexpr std::uintptr_t GameObject_addToColorGroup_f2162f97_elf_va = 0x00646d6cu;

using GameObject_addToCustomScaleX_c2059029_fn = void (*)(GameObject*, float);
inline constexpr std::uintptr_t GameObject_addToCustomScaleX_c2059029_elf_va = 0x006442e4u;

using GameObject_addToCustomScaleY_e5881281_fn = void (*)(GameObject*, float);
inline constexpr std::uintptr_t GameObject_addToCustomScaleY_e5881281_elf_va = 0x0064430cu;

using GameObject_addToOpacityGroup_dfe47537_fn = void (*)(GameObject*, int);
inline constexpr std::uintptr_t GameObject_addToOpacityGroup_dfe47537_elf_va = 0x00646f4cu;

using GameObject_addToTempOffset_9347fd99_fn = void (*)(GameObject*, double, double);
inline constexpr std::uintptr_t GameObject_addToTempOffset_9347fd99_elf_va = 0x006440b4u;

using GameObject_assignUniqueID_8c3ff7e2_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_assignUniqueID_8c3ff7e2_elf_va = 0x0064225cu;

using GameObject_belongsToGroup_8d1bb54f_fn = bool (*)(GameObject*, int);
inline constexpr std::uintptr_t GameObject_belongsToGroup_8d1bb54f_elf_va = 0x00646c10u;

using GameObject_calculateOrientedBox_1d719181_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_calculateOrientedBox_1d719181_elf_va = 0x00647c00u;

using GameObject_canChangeCustomColor_cd15562d_fn = bool (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_canChangeCustomColor_cd15562d_elf_va = 0x00648444u;

using GameObject_canChangeMainColor_520efe4c_fn = bool (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_canChangeMainColor_520efe4c_elf_va = 0x00648410u;

using GameObject_canChangeSecondaryColor_3499563f_fn = bool (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_canChangeSecondaryColor_3499563f_elf_va = 0x00648424u;

using GameObject_canRotateFree_efa00e1e_fn = bool (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_canRotateFree_efa00e1e_elf_va = 0x00646068u;

using GameObject_commonInteractiveSetup_32a61b76_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_commonInteractiveSetup_32a61b76_elf_va = 0x0064854cu;

using GameObject_commonSetup_3ea8892f_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_commonSetup_3ea8892f_elf_va = 0x00643334u;

using GameObject_copyGroups_23c94ba8_fn = void (*)(GameObject*, GameObject*);
inline constexpr std::uintptr_t GameObject_copyGroups_23c94ba8_elf_va = 0x00646ba8u;

using GameObject_createColorGroupContainer_48203e63_fn = void (*)(GameObject*, int);
inline constexpr std::uintptr_t GameObject_createColorGroupContainer_48203e63_elf_va = 0x00646c60u;

using GameObject_createGroupContainer_c469b781_fn = void (*)(GameObject*, int);
inline constexpr std::uintptr_t GameObject_createGroupContainer_c469b781_elf_va = 0x006469acu;

using GameObject_createOpacityGroupContainer_67d085ba_fn = void (*)(GameObject*, int);
inline constexpr std::uintptr_t GameObject_createOpacityGroupContainer_67d085ba_elf_va = 0x00646e40u;

using GameObject_createSpriteColor_5474ab5a_fn = void (*)(GameObject*, int);
inline constexpr std::uintptr_t GameObject_createSpriteColor_5474ab5a_elf_va = 0x0064325cu;

using GameObject_deselectObject_9446695b_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_deselectObject_9446695b_elf_va = 0x006479a8u;

using GameObject_destroyObject_14444298_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_destroyObject_14444298_elf_va = 0x006448f4u;

using GameObject_determineSlopeDirection_8255e7ad_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_determineSlopeDirection_8255e7ad_elf_va = 0x00645c5cu;

using GameObject_didScaleXChange_fed359e8_fn = bool (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_didScaleXChange_fed359e8_elf_va = 0x006443f4u;

using GameObject_didScaleYChange_ff36d452_fn = bool (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_didScaleYChange_ff36d452_elf_va = 0x00644420u;

using GameObject_dirtifyObjectPos_beb8e0ad_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_dirtifyObjectPos_beb8e0ad_elf_va = 0x00644070u;

using GameObject_dirtifyObjectRect_6285c42a_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_dirtifyObjectRect_6285c42a_elf_va = 0x00644060u;

using GameObject_disableObject_b70643e2_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_disableObject_b70643e2_elf_va = 0x00644974u;

using GameObject_dontCountTowardsLimit_67b1192a_fn = bool (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_dontCountTowardsLimit_67b1192a_elf_va = 0x0064b764u;

using GameObject_duplicateAttributes_c775f2eb_fn = void (*)(GameObject*, GameObject*);
inline constexpr std::uintptr_t GameObject_duplicateAttributes_c775f2eb_elf_va = 0x0064a2c4u;

using GameObject_duplicateColorMode_066af259_fn = void (*)(GameObject*, GameObject*);
inline constexpr std::uintptr_t GameObject_duplicateColorMode_066af259_elf_va = 0x0064a1d8u;

using GameObject_duplicateValues_6e5b54bc_fn = void (*)(GameObject*, GameObject*);
inline constexpr std::uintptr_t GameObject_duplicateValues_6e5b54bc_elf_va = 0x0064a3a4u;

using GameObject_fastRotateObject_57a87a21_fn = void (*)(GameObject*, float);
inline constexpr std::uintptr_t GameObject_fastRotateObject_57a87a21_elf_va = 0x00647d08u;

using GameObject_getColorIndex_f9c2b06e_fn = int (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_getColorIndex_f9c2b06e_elf_va = 0x0064b5a8u;

using GameObject_getGroupDisabled_40118aa1_fn = bool (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_getGroupDisabled_40118aa1_elf_va = 0x00646ff0u;

using GameObject_getGroupID_bfc85d33_fn = int (*)(GameObject*, int);
inline constexpr std::uintptr_t GameObject_getGroupID_bfc85d33_elf_va = 0x00646b88u;

using GameObject_getMainColorMode_109b7a72_fn = int (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_getMainColorMode_109b7a72_elf_va = 0x0064847cu;

using GameObject_getObjectDirection_458f2152_fn = int (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_getObjectDirection_458f2152_elf_va = 0x00645f14u;

using GameObject_getObjectRadius_0513a77d_fn = float (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_getObjectRadius_0513a77d_elf_va = 0x0064b6a0u;

using GameObject_getObjectZOrder_b82a9ad0_fn = int (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_getObjectZOrder_b82a9ad0_elf_va = 0x006465dcu;

using GameObject_getParentMode_b587e23a_fn = int (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_getParentMode_b587e23a_elf_va = 0x00645770u;

using GameObject_getSecondaryColorMode_5e398cb8_fn = int (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_getSecondaryColorMode_5e398cb8_elf_va = 0x006484c4u;

using GameObject_getSlopeAngle_7dfe8732_fn = float (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_getSlopeAngle_7dfe8732_elf_va = 0x00645eb4u;

using GameObject_groupOpacityMod_3fc43a93_fn = float (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_groupOpacityMod_3fc43a93_elf_va = 0x00647528u;

using GameObject_groupWasDisabled_e7edea36_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_groupWasDisabled_e7edea36_elf_va = 0x00647010u;

using GameObject_groupWasEnabled_314edc1c_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_groupWasEnabled_314edc1c_elf_va = 0x00646ff8u;

using GameObject_hasSecondaryColor_183301bc_fn = bool (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_hasSecondaryColor_183301bc_elf_va = 0x0064a0f8u;

using GameObject_ignoreEditorDuration_ecd2ce7e_fn = bool (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_ignoreEditorDuration_ecd2ce7e_elf_va = 0x0064be20u;

using GameObject_ignoreEnter_8175ab80_fn = bool (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_ignoreEnter_8175ab80_elf_va = 0x00643fb8u;

using GameObject_ignoreFade_765f482d_fn = bool (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_ignoreFade_765f482d_elf_va = 0x00643fb0u;

using GameObject_isBasicTrigger_c91b0338_fn = bool (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_isBasicTrigger_c91b0338_elf_va = 0x0064c1b0u;

using GameObject_isColorObject_39cce1d7_fn = bool (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_isColorObject_39cce1d7_elf_va = 0x0064a108u;

using GameObject_isColorTrigger_e9ae7bc7_fn = bool (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_isColorTrigger_e9ae7bc7_elf_va = 0x0064b558u;

using GameObject_isConfigurablePortal_d7b35f3e_fn = bool (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_isConfigurablePortal_d7b35f3e_elf_va = 0x0064c23cu;

using GameObject_isEditorSpawnableTrigger_e854f120_fn = bool (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_isEditorSpawnableTrigger_e854f120_elf_va = 0x0064aee8u;

using GameObject_isFacingDown_f0a416a9_fn = bool (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_isFacingDown_f0a416a9_elf_va = 0x0064827cu;

using GameObject_isFacingLeft_807c83f1_fn = bool (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_isFacingLeft_807c83f1_elf_va = 0x00648334u;

using GameObject_isSettingsObject_b57ca44c_fn = bool (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_isSettingsObject_b57ca44c_elf_va = 0x0064be04u;

using GameObject_isSpawnableTrigger_798d2042_fn = bool (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_isSpawnableTrigger_798d2042_elf_va = 0x0064b160u;

using GameObject_isSpecialObject_a6686a26_fn = bool (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_isSpecialObject_a6686a26_elf_va = 0x0064b6e4u;

using GameObject_isSpeedObject_0deb9953_fn = bool (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_isSpeedObject_0deb9953_elf_va = 0x0064b628u;

using GameObject_isStoppableTrigger_c3c7633f_fn = bool (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_isStoppableTrigger_c3c7633f_elf_va = 0x0064b3f8u;

using GameObject_isTrigger_d096c122_fn = bool (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_isTrigger_d096c122_elf_va = 0x0064ac70u;

using GameObject_makeInvisible_43e5ffdc_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_makeInvisible_43e5ffdc_elf_va = 0x00644920u;

using GameObject_makeVisible_ab1a32a3_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_makeVisible_ab1a32a3_elf_va = 0x0064494cu;

using GameObject_opacityModForMode_177a82b9_fn = float (*)(GameObject*, int, bool);
inline constexpr std::uintptr_t GameObject_opacityModForMode_177a82b9_elf_va = 0x0064a534u;

using GameObject_playDestroyObjectAnim_5230d6f8_fn = void (*)(GameObject*, GJBaseGameLayer*);
inline constexpr std::uintptr_t GameObject_playDestroyObjectAnim_5230d6f8_elf_va = 0x009b2ce4u;

using GameObject_playShineEffect_f342843d_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_playShineEffect_f342843d_elf_va = 0x006449c0u;

using GameObject_quickUpdatePosition_f3def70c_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_quickUpdatePosition_f3def70c_elf_va = 0x0065b144u;

using GameObject_quickUpdatePosition2_7df28c60_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_quickUpdatePosition2_7df28c60_elf_va = 0x00644168u;

using GameObject_removeColorSprite_e32f64f7_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_removeColorSprite_e32f64f7_elf_va = 0x00642b6cu;

using GameObject_removeGlow_4a4bf896_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_removeGlow_4a4bf896_elf_va = 0x00642b28u;

using GameObject_resetColorGroups_dc05d306_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_resetColorGroups_dc05d306_elf_va = 0x00646e10u;

using GameObject_resetGroupDisabled_61059c52_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_resetGroupDisabled_61059c52_elf_va = 0x00647028u;

using GameObject_resetGroups_f48abb61_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_resetGroups_f48abb61_elf_va = 0x00646b80u;

using GameObject_resetMainColorMode_f43f4c8a_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_resetMainColorMode_f43f4c8a_elf_va = 0x0064a080u;

using GameObject_resetMoveOffset_2bf1a981_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_resetMoveOffset_2bf1a981_elf_va = 0x00642fa0u;

using GameObject_resetRScaleForced_06b428a8_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_resetRScaleForced_06b428a8_elf_va = 0x0064428cu;

using GameObject_resetSecondaryColorMode_a5faa70b_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_resetSecondaryColorMode_a5faa70b_elf_va = 0x0064a0bcu;

using GameObject_setAreaOpacity_1f6d0b96_fn = void (*)(GameObject*, float, float, int);
inline constexpr std::uintptr_t GameObject_setAreaOpacity_1f6d0b96_elf_va = 0x0064444cu;

using GameObject_setCustomZLayer_0c5439da_fn = void (*)(GameObject*, int);
inline constexpr std::uintptr_t GameObject_setCustomZLayer_0c5439da_elf_va = 0x00646098u;

using GameObject_setDefaultMainColorMode_dc025881_fn = void (*)(GameObject*, int);
inline constexpr std::uintptr_t GameObject_setDefaultMainColorMode_dc025881_elf_va = 0x0064850cu;

using GameObject_setDefaultSecondaryColorMode_7998a1f5_fn = void (*)(GameObject*, int);
inline constexpr std::uintptr_t GameObject_setDefaultSecondaryColorMode_7998a1f5_elf_va = 0x00648620u;

using GameObject_setMainColorMode_d947f310_fn = void (*)(GameObject*, int);
inline constexpr std::uintptr_t GameObject_setMainColorMode_d947f310_elf_va = 0x0064a008u;

using GameObject_setSecondaryColorMode_b2487994_fn = void (*)(GameObject*, int);
inline constexpr std::uintptr_t GameObject_setSecondaryColorMode_b2487994_elf_va = 0x0064a044u;

using GameObject_setupColorSprite_881c1578_fn = void (*)(GameObject*, int, bool);
inline constexpr std::uintptr_t GameObject_setupColorSprite_881c1578_elf_va = 0x0064aa74u;

using GameObject_setupPixelScale_bf411606_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_setupPixelScale_bf411606_elf_va = 0x00984340u;

using GameObject_setupSpriteSize_736bff48_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_setupSpriteSize_736bff48_elf_va = 0x0064c2e8u;

using GameObject_shouldLockX_9651e09c_fn = bool (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_shouldLockX_9651e09c_elf_va = 0x00643078u;

using GameObject_shouldNotHideAnimFreeze_eb79c509_fn = bool (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_shouldNotHideAnimFreeze_eb79c509_elf_va = 0x009b26ccu;

using GameObject_shouldShowPickupEffects_df101656_fn = bool (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_shouldShowPickupEffects_df101656_elf_va = 0x009b2a1cu;

using GameObject_slopeFloorTop_05933268_fn = bool (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_slopeFloorTop_05933268_elf_va = 0x006479d0u;

using GameObject_slopeWallLeft_49e8f873_fn = bool (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_slopeWallLeft_49e8f873_elf_va = 0x006479b0u;

using GameObject_slopeYPos_5654b1d9_fn = double (*)(GameObject*, GameObject*);
inline constexpr std::uintptr_t GameObject_slopeYPos_5654b1d9_elf_va = 0x00647b8cu;

using GameObject_slopeYPos_18ac526c_fn = double (*)(GameObject*, float);
inline constexpr std::uintptr_t GameObject_slopeYPos_18ac526c_elf_va = 0x006479f4u;

using GameObject_spawnDefaultPickupParticle_2bbec749_fn = void (*)(GameObject*, GJBaseGameLayer*);
inline constexpr std::uintptr_t GameObject_spawnDefaultPickupParticle_2bbec749_elf_va = 0x009b2a90u;

using GameObject_updateBlendMode_f5bee39b_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_updateBlendMode_f5bee39b_elf_va = 0x00645a24u;

using GameObject_updateCustomColorType_677fb5e2_fn = void (*)(GameObject*, short);
inline constexpr std::uintptr_t GameObject_updateCustomColorType_677fb5e2_elf_va = 0x0064a604u;

using GameObject_updateCustomScaleX_6002fdf8_fn = void (*)(GameObject*, float);
inline constexpr std::uintptr_t GameObject_updateCustomScaleX_6002fdf8_elf_va = 0x00644334u;

using GameObject_updateCustomScaleY_4ef4033d_fn = void (*)(GameObject*, float);
inline constexpr std::uintptr_t GameObject_updateCustomScaleY_4ef4033d_elf_va = 0x00644394u;

using GameObject_updateHSVState_56e45509_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_updateHSVState_56e45509_elf_va = 0x006475c0u;

using GameObject_updateIsOriented_052d3986_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_updateIsOriented_052d3986_elf_va = 0x00647c78u;

using GameObject_updateMainColor_ea3787c1_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_updateMainColor_ea3787c1_elf_va = 0x0064a918u;

using GameObject_updateMainColorOnly_a307761c_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_updateMainColorOnly_a307761c_elf_va = 0x0064a958u;

using GameObject_updateMainOpacity_e78d3571_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_updateMainOpacity_e78d3571_elf_va = 0x0064a5acu;

using GameObject_updateObjectEditorColor_b6f8eba3_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_updateObjectEditorColor_b6f8eba3_elf_va = 0x0064786cu;

using GameObject_updateSecondaryColor_2cd8943f_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_updateSecondaryColor_2cd8943f_elf_va = 0x0064a9b4u;

using GameObject_updateSecondaryColorOnly_23a226e1_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_updateSecondaryColorOnly_23a226e1_elf_va = 0x0064aa1cu;

using GameObject_updateSecondaryOpacity_c9606e0d_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_updateSecondaryOpacity_c9606e0d_elf_va = 0x0064a5d8u;

using GameObject_updateStartPos_59a56d82_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_updateStartPos_59a56d82_elf_va = 0x00642dacu;

using GameObject_updateUnmodifiedPositions_5f7edbd9_fn = void (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_updateUnmodifiedPositions_5f7edbd9_elf_va = 0x00644128u;

using GameObject_usesFreezeAnimation_68cc2866_fn = bool (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_usesFreezeAnimation_68cc2866_elf_va = 0x009b25c4u;

using GameObject_usesSpecialAnimation_24a1ffe0_fn = bool (*)(GameObject*);
inline constexpr std::uintptr_t GameObject_usesSpecialAnimation_24a1ffe0_elf_va = 0x009b26dcu;

using GJBaseGameLayer_update_af162fb3_fn = void (*)(GJBaseGameLayer*, float);
inline constexpr std::uintptr_t GJBaseGameLayer_update_af162fb3_elf_va = 0x0089d808u;

using GJBaseGameLayer_init_8d7e61b1_fn = bool (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_init_8d7e61b1_elf_va = 0x00892ebcu;

using GJBaseGameLayer_visit_25721a10_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_visit_25721a10_elf_va = 0x0086aca0u;

using GJBaseGameLayer_opacityForObject_32ba715d_fn = float (*)(GJBaseGameLayer*, GameObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_opacityForObject_32ba715d_elf_va = 0x00855714u;

using GJBaseGameLayer_objectsCollided_0fa33766_fn = void (*)(GJBaseGameLayer*, int, int);
inline constexpr std::uintptr_t GJBaseGameLayer_objectsCollided_0fa33766_elf_va = 0x0085552cu;

using GJBaseGameLayer_updateDebugDraw_369fd169_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_updateDebugDraw_369fd169_elf_va = 0x00854a2cu;

using GJBaseGameLayer_addToSection_968e70c7_fn = void (*)(GJBaseGameLayer*, GameObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_addToSection_968e70c7_elf_va = 0x00878b60u;

using GJBaseGameLayer_removeFromGroup_1b7c03af_fn = void (*)(GJBaseGameLayer*, GameObject*, int);
inline constexpr std::uintptr_t GJBaseGameLayer_removeFromGroup_1b7c03af_elf_va = 0x00860240u;

using GJBaseGameLayer_updateObjectSection_1de990e5_fn = void (*)(GJBaseGameLayer*, GameObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_updateObjectSection_1de990e5_elf_va = 0x008614c8u;

using GJBaseGameLayer_updateScreenRotation_735d8738_fn = void (*)(GJBaseGameLayer*, float, bool, bool, float, int, float, int, int);
inline constexpr std::uintptr_t GJBaseGameLayer_updateScreenRotation_735d8738_elf_va = 0x0087d650u;

using GJBaseGameLayer_updateTimeWarp_4af8088d_fn = void (*)(GJBaseGameLayer*, float);
inline constexpr std::uintptr_t GJBaseGameLayer_updateTimeWarp_4af8088d_elf_va = 0x00854904u;

using GJBaseGameLayer_applyTimeWarp_031ca75f_fn = void (*)(GJBaseGameLayer*, float);
inline constexpr std::uintptr_t GJBaseGameLayer_applyTimeWarp_031ca75f_elf_va = 0x00855b18u;

using GJBaseGameLayer_checkpointActivated_8841e91e_fn = void (*)(GJBaseGameLayer*, CheckpointGameObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_checkpointActivated_8841e91e_elf_va = 0x0086a734u;

using GJBaseGameLayer_activateResetTrigger_7f23677f_fn = void (*)(GJBaseGameLayer*, EffectGameObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_activateResetTrigger_7f23677f_elf_va = 0x0086528cu;

using GJBaseGameLayer_addGuideArt_039b8205_fn = bool (*)(GJBaseGameLayer*, GameObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_addGuideArt_039b8205_elf_va = 0x008698b4u;

using GJBaseGameLayer_addPoints_5982c995_fn = void (*)(GJBaseGameLayer*, int);
inline constexpr std::uintptr_t GJBaseGameLayer_addPoints_5982c995_elf_va = 0x0086624cu;

using GJBaseGameLayer_addToGroupParents_3e3445b5_fn = void (*)(GJBaseGameLayer*, GameObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_addToGroupParents_3e3445b5_elf_va = 0x00860394u;

using GJBaseGameLayer_addToGroups_72b2eb78_fn = void (*)(GJBaseGameLayer*, GameObject*, bool);
inline constexpr std::uintptr_t GJBaseGameLayer_addToGroups_72b2eb78_elf_va = 0x0085d1dcu;

using GJBaseGameLayer_addUIObject_2c10a6f7_fn = void (*)(GJBaseGameLayer*, GameObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_addUIObject_2c10a6f7_elf_va = 0x0087849cu;

using GJBaseGameLayer_animatePortalY_dd2907ce_fn = void (*)(GJBaseGameLayer*, float, float, float, float);
inline constexpr std::uintptr_t GJBaseGameLayer_animatePortalY_dd2907ce_elf_va = 0x0087d444u;

using GJBaseGameLayer_applyLevelSettings_bf70bfac_fn = void (*)(GJBaseGameLayer*, GameObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_applyLevelSettings_bf70bfac_elf_va = 0x008666dcu;

using GJBaseGameLayer_asyncBGLoaded_468a5917_fn = void (*)(GJBaseGameLayer*, int);
inline constexpr std::uintptr_t GJBaseGameLayer_asyncBGLoaded_468a5917_elf_va = 0x00858034u;

using GJBaseGameLayer_asyncGLoaded_f8e4ca69_fn = void (*)(GJBaseGameLayer*, int);
inline constexpr std::uintptr_t GJBaseGameLayer_asyncGLoaded_f8e4ca69_elf_va = 0x008580c0u;

using GJBaseGameLayer_asyncMGLoaded_84d96c88_fn = void (*)(GJBaseGameLayer*, int);
inline constexpr std::uintptr_t GJBaseGameLayer_asyncMGLoaded_84d96c88_elf_va = 0x008580e8u;

using GJBaseGameLayer_atlasValue_a5033900_fn = int (*)(GJBaseGameLayer*, int);
inline constexpr std::uintptr_t GJBaseGameLayer_atlasValue_a5033900_elf_va = 0x0085833cu;

using GJBaseGameLayer_bumpPlayer_1cbc8cc8_fn = void (*)(GJBaseGameLayer*, PlayerObject*, EffectGameObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_bumpPlayer_1cbc8cc8_elf_va = 0x0088b368u;

using GJBaseGameLayer_buttonIDToButton_234e8ba4_fn = int (*)(GJBaseGameLayer*, int);
inline constexpr std::uintptr_t GJBaseGameLayer_buttonIDToButton_234e8ba4_elf_va = 0x008664e0u;

using GJBaseGameLayer_calculateColorGroups_ca76625e_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_calculateColorGroups_ca76625e_elf_va = 0x00881518u;

using GJBaseGameLayer_cameraMoveY_94f1de5f_fn = void (*)(GJBaseGameLayer*, float, float, float, bool);
inline constexpr std::uintptr_t GJBaseGameLayer_cameraMoveY_94f1de5f_elf_va = 0x0087d384u;

using GJBaseGameLayer_canBeActivatedByPlayer_c4404d0c_fn = bool (*)(GJBaseGameLayer*, PlayerObject*, EffectGameObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_canBeActivatedByPlayer_c4404d0c_elf_va = 0x00887948u;

using GJBaseGameLayer_canTouchObject_e730e2fd_fn = bool (*)(GJBaseGameLayer*, GameObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_canTouchObject_e730e2fd_elf_va = 0x0085afd0u;

using GJBaseGameLayer_checkCameraLimitAfterTeleport_a7a107ed_fn = void (*)(GJBaseGameLayer*, PlayerObject*, float);
inline constexpr std::uintptr_t GJBaseGameLayer_checkCameraLimitAfterTeleport_a7a107ed_elf_va = 0x0087f874u;

using GJBaseGameLayer_checkCollision_1b5da00e_fn = bool (*)(GJBaseGameLayer*, int, int);
inline constexpr std::uintptr_t GJBaseGameLayer_checkCollision_1b5da00e_elf_va = 0x0085b754u;

using GJBaseGameLayer_checkCollisions_f3c1108b_fn = int (*)(GJBaseGameLayer*, PlayerObject*, float, bool);
inline constexpr std::uintptr_t GJBaseGameLayer_checkCollisions_f3c1108b_elf_va = 0x00894970u;

using GJBaseGameLayer_checkRepellPlayer_a16de4cf_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_checkRepellPlayer_a16de4cf_elf_va = 0x00866264u;

using GJBaseGameLayer_checkSpawnObjects_673954de_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_checkSpawnObjects_673954de_elf_va = 0x00884b14u;

using GJBaseGameLayer_clearActivatedAudioTriggers_f0f81452_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_clearActivatedAudioTriggers_f0f81452_elf_va = 0x00868e6cu;

using GJBaseGameLayer_clearPickedUpItems_8ee767d9_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_clearPickedUpItems_8ee767d9_elf_va = 0x0085a6b8u;

using GJBaseGameLayer_collectedObject_a8c85659_fn = void (*)(GJBaseGameLayer*, EffectGameObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_collectedObject_a8c85659_elf_va = 0x00890e78u;

using GJBaseGameLayer_countCollectedUserCoins_b2d5e6a5_fn = int (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_countCollectedUserCoins_b2d5e6a5_elf_va = 0x0085a3f4u;

using GJBaseGameLayer_createBackground_f531fc80_fn = void (*)(GJBaseGameLayer*, int);
inline constexpr std::uintptr_t GJBaseGameLayer_createBackground_f531fc80_elf_va = 0x00856fc8u;

using GJBaseGameLayer_createGroundLayer_d9ed1543_fn = void (*)(GJBaseGameLayer*, int, int);
inline constexpr std::uintptr_t GJBaseGameLayer_createGroundLayer_d9ed1543_elf_va = 0x00857360u;

using GJBaseGameLayer_createMiddleground_2e96fd10_fn = void (*)(GJBaseGameLayer*, int);
inline constexpr std::uintptr_t GJBaseGameLayer_createMiddleground_2e96fd10_elf_va = 0x00857294u;

using GJBaseGameLayer_createPlayer_739bd691_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_createPlayer_739bd691_elf_va = 0x00856bc8u;

using GJBaseGameLayer_createPlayerCollisionBlock_5239f328_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_createPlayerCollisionBlock_5239f328_elf_va = 0x0085b2c0u;

using GJBaseGameLayer_createTextLayers_fcd6819e_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_createTextLayers_fcd6819e_elf_va = 0x008584ccu;

using GJBaseGameLayer_destroyObject_853b7cb7_fn = void (*)(GJBaseGameLayer*, GameObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_destroyObject_853b7cb7_elf_va = 0x0088b248u;

using GJBaseGameLayer_exitStaticCamera_6cae14be_fn = void (*)(GJBaseGameLayer*, bool, bool, float, int, float, bool, float, bool);
inline constexpr std::uintptr_t GJBaseGameLayer_exitStaticCamera_6cae14be_elf_va = 0x00880314u;

using GJBaseGameLayer_flipFinished_6139a3f4_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_flipFinished_6139a3f4_elf_va = 0x0086a448u;

using GJBaseGameLayer_flipGravity_37765434_fn = void (*)(GJBaseGameLayer*, PlayerObject*, bool, bool);
inline constexpr std::uintptr_t GJBaseGameLayer_flipGravity_37765434_elf_va = 0x00859b0cu;

using GJBaseGameLayer_flipObjects_e9862c8f_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_flipObjects_e9862c8f_elf_va = 0x0086a4a4u;

using GJBaseGameLayer_generateEnterEasingBuffer_68de1fa2_fn = int (*)(GJBaseGameLayer*, int, float);
inline constexpr std::uintptr_t GJBaseGameLayer_generateEnterEasingBuffer_68de1fa2_elf_va = 0x008850c0u;

using GJBaseGameLayer_generateSpawnRemap_1419ad05_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_generateSpawnRemap_1419ad05_elf_va = 0x00892d24u;

using GJBaseGameLayer_generateTargetGroups_8271e517_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_generateTargetGroups_8271e517_elf_va = 0x00887ac8u;

using GJBaseGameLayer_generateVisibilityGroups_81b14615_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_generateVisibilityGroups_81b14615_elf_va = 0x00882e54u;

using GJBaseGameLayer_getBumpMod_078a13f9_fn = float (*)(GJBaseGameLayer*, PlayerObject*, int);
inline constexpr std::uintptr_t GJBaseGameLayer_getBumpMod_078a13f9_elf_va = 0x0085b008u;

using GJBaseGameLayer_getCameraEdgeValue_b4a560b1_fn = float (*)(GJBaseGameLayer*, int);
inline constexpr std::uintptr_t GJBaseGameLayer_getCameraEdgeValue_b4a560b1_elf_va = 0x00865f10u;

using GJBaseGameLayer_getCenterGroupObject_486aa725_fn = GameObject* (*)(GJBaseGameLayer*, int, int);
inline constexpr std::uintptr_t GJBaseGameLayer_getCenterGroupObject_486aa725_elf_va = 0x0085d870u;

using GJBaseGameLayer_getEnterEasingKey_836da465_fn = int (*)(GJBaseGameLayer*, int, float);
inline constexpr std::uintptr_t GJBaseGameLayer_getEnterEasingKey_836da465_elf_va = 0x0085841cu;

using GJBaseGameLayer_getEnterEasingValue_97fb3595_fn = float (*)(GJBaseGameLayer*, float, int, float, int);
inline constexpr std::uintptr_t GJBaseGameLayer_getEnterEasingValue_97fb3595_elf_va = 0x0085846cu;

using GJBaseGameLayer_getGroundHeight_1fad79a1_fn = float (*)(GJBaseGameLayer*, PlayerObject*, int);
inline constexpr std::uintptr_t GJBaseGameLayer_getGroundHeight_1fad79a1_elf_va = 0x0085a120u;

using GJBaseGameLayer_getGroundHeightForMode_e9ef6d81_fn = float (*)(GJBaseGameLayer*, int);
inline constexpr std::uintptr_t GJBaseGameLayer_getGroundHeightForMode_e9ef6d81_elf_va = 0x00858ea4u;

using GJBaseGameLayer_getGroupParent_852d7fee_fn = GameObject* (*)(GJBaseGameLayer*, int);
inline constexpr std::uintptr_t GJBaseGameLayer_getGroupParent_852d7fee_elf_va = 0x0085d864u;

using GJBaseGameLayer_getItemValue_82b99542_fn = double (*)(GJBaseGameLayer*, int, int);
inline constexpr std::uintptr_t GJBaseGameLayer_getItemValue_82b99542_elf_va = 0x00865440u;

using GJBaseGameLayer_getMaxPortalY_728e3d09_fn = float (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_getMaxPortalY_728e3d09_elf_va = 0x0085a06cu;

using GJBaseGameLayer_getMinPortalY_e1e6d5a6_fn = float (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_getMinPortalY_e1e6d5a6_elf_va = 0x00859f80u;

using GJBaseGameLayer_getModifiedDelta_2d65cfac_fn = double (*)(GJBaseGameLayer*, float);
inline constexpr std::uintptr_t GJBaseGameLayer_getModifiedDelta_2d65cfac_elf_va = 0x00866168u;

using GJBaseGameLayer_getOtherPlayer_dd70fe5e_fn = PlayerObject* (*)(GJBaseGameLayer*, PlayerObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_getOtherPlayer_dd70fe5e_elf_va = 0x0085a0fcu;

using GJBaseGameLayer_getPlayerButtonID_63f97677_fn = int (*)(GJBaseGameLayer*, int, bool);
inline constexpr std::uintptr_t GJBaseGameLayer_getPlayerButtonID_63f97677_elf_va = 0x00866480u;

using GJBaseGameLayer_getPlayTimerFullSeconds_10a6ce81_fn = int (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_getPlayTimerFullSeconds_10a6ce81_elf_va = 0x00866240u;

using GJBaseGameLayer_getPlayTimerMilli_3226db38_fn = int (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_getPlayTimerMilli_3226db38_elf_va = 0x00866220u;

using GJBaseGameLayer_getScaledGroundHeight_beef7c0d_fn = float (*)(GJBaseGameLayer*, float);
inline constexpr std::uintptr_t GJBaseGameLayer_getScaledGroundHeight_beef7c0d_elf_va = 0x0085b298u;

using GJBaseGameLayer_getSingleGroupObject_6e84d07c_fn = GameObject* (*)(GJBaseGameLayer*, int);
inline constexpr std::uintptr_t GJBaseGameLayer_getSingleGroupObject_6e84d07c_elf_va = 0x0085d7b0u;

using GJBaseGameLayer_getSpecialKey_a3137c35_fn = int (*)(GJBaseGameLayer*, int, bool, bool);
inline constexpr std::uintptr_t GJBaseGameLayer_getSpecialKey_a3137c35_elf_va = 0x00860a10u;

using GJBaseGameLayer_getTargetFlyCameraY_3bce1487_fn = float (*)(GJBaseGameLayer*, GameObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_getTargetFlyCameraY_3bce1487_elf_va = 0x00859e98u;

using GJBaseGameLayer_gravBumpPlayer_a1eeab1a_fn = void (*)(GJBaseGameLayer*, PlayerObject*, EffectGameObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_gravBumpPlayer_a1eeab1a_elf_va = 0x0088b4f0u;

using GJBaseGameLayer_handleButton_4aea84a0_fn = void (*)(GJBaseGameLayer*, bool, int, bool);
inline constexpr std::uintptr_t GJBaseGameLayer_handleButton_4aea84a0_elf_va = 0x0088c758u;

using GJBaseGameLayer_hasUniqueCoin_ff6ede40_fn = bool (*)(GJBaseGameLayer*, EffectGameObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_hasUniqueCoin_ff6ede40_elf_va = 0x0085a6c0u;

using GJBaseGameLayer_increaseBatchNodeCapacity_f72f9482_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_increaseBatchNodeCapacity_f72f9482_elf_va = 0x008581b0u;

using GJBaseGameLayer_isButtonAllowed_8ba08e62_fn = bool (*)(GJBaseGameLayer*, bool, int, bool);
inline constexpr std::uintptr_t GJBaseGameLayer_isButtonAllowed_8ba08e62_elf_va = 0x0088370cu;

using GJBaseGameLayer_isFlipping_cb9a6e54_fn = bool (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_isFlipping_cb9a6e54_elf_va = 0x0086a484u;

using GJBaseGameLayer_isPlayer2Button_6441885d_fn = bool (*)(GJBaseGameLayer*, int);
inline constexpr std::uintptr_t GJBaseGameLayer_isPlayer2Button_6441885d_elf_va = 0x00866474u;

using GJBaseGameLayer_loadLevelSettings_dc5503b6_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_loadLevelSettings_dc5503b6_elf_va = 0x0086673cu;

using GJBaseGameLayer_loadStartPosObject_2ad85cec_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_loadStartPosObject_2ad85cec_elf_va = 0x0089d6c0u;

using GJBaseGameLayer_loadUpToPosition_398b7a58_fn = void (*)(GJBaseGameLayer*, float, int, int);
inline constexpr std::uintptr_t GJBaseGameLayer_loadUpToPosition_398b7a58_elf_va = 0x0089d2e8u;

using GJBaseGameLayer_maxZOrderForShaderZ_bd10ae07_fn = int (*)(GJBaseGameLayer*, int);
inline constexpr std::uintptr_t GJBaseGameLayer_maxZOrderForShaderZ_bd10ae07_elf_va = 0x0085cf38u;

using GJBaseGameLayer_minZOrderForShaderZ_618dee84_fn = int (*)(GJBaseGameLayer*, int);
inline constexpr std::uintptr_t GJBaseGameLayer_minZOrderForShaderZ_618dee84_elf_va = 0x0085cf18u;

using GJBaseGameLayer_moveObjectsSilent_4551fa7c_fn = void (*)(GJBaseGameLayer*, int, double, double);
inline constexpr std::uintptr_t GJBaseGameLayer_moveObjectsSilent_4551fa7c_elf_va = 0x008631a0u;

using GJBaseGameLayer_moveObjectToStaticGroup_2167f822_fn = void (*)(GJBaseGameLayer*, GameObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_moveObjectToStaticGroup_2167f822_elf_va = 0x00863e34u;

using GJBaseGameLayer_objectIntersectsCircle_ab253067_fn = bool (*)(GJBaseGameLayer*, GameObject*, GameObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_objectIntersectsCircle_ab253067_elf_va = 0x00858f04u;

using GJBaseGameLayer_optimizeMoveGroups_4e4191f2_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_optimizeMoveGroups_4e4191f2_elf_va = 0x008816c0u;

using GJBaseGameLayer_orderSpawnObjects_0b835554_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_orderSpawnObjects_0b835554_elf_va = 0x008697dcu;

using GJBaseGameLayer_performMathOperation_6982322e_fn = double (*)(GJBaseGameLayer*, double, double, int);
inline constexpr std::uintptr_t GJBaseGameLayer_performMathOperation_6982322e_elf_va = 0x008654ccu;

using GJBaseGameLayer_performMathRounding_f04da422_fn = double (*)(GJBaseGameLayer*, double, int);
inline constexpr std::uintptr_t GJBaseGameLayer_performMathRounding_f04da422_elf_va = 0x00865530u;

using GJBaseGameLayer_pickupItem_81874c7b_fn = void (*)(GJBaseGameLayer*, EffectGameObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_pickupItem_81874c7b_elf_va = 0x0085a1d4u;

using GJBaseGameLayer_playAnimationCommand_368480cf_fn = void (*)(GJBaseGameLayer*, int, int);
inline constexpr std::uintptr_t GJBaseGameLayer_playAnimationCommand_368480cf_elf_va = 0x0085d3f4u;

using GJBaseGameLayer_playerCircleCollision_81bce839_fn = bool (*)(GJBaseGameLayer*, PlayerObject*, GameObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_playerCircleCollision_81bce839_elf_va = 0x008591a4u;

using GJBaseGameLayer_playerIntersectsCircle_f8899c26_fn = bool (*)(GJBaseGameLayer*, PlayerObject*, GameObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_playerIntersectsCircle_f8899c26_elf_va = 0x008590d4u;

using GJBaseGameLayer_playerTouchedObject_731412eb_fn = void (*)(GJBaseGameLayer*, PlayerObject*, GameObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_playerTouchedObject_731412eb_elf_va = 0x008877e0u;

using GJBaseGameLayer_playerTouchedTrigger_a2486b9b_fn = void (*)(GJBaseGameLayer*, PlayerObject*, EffectGameObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_playerTouchedTrigger_a2486b9b_elf_va = 0x00887514u;

using GJBaseGameLayer_playerWasTouchingObject_de3e689a_fn = bool (*)(GJBaseGameLayer*, PlayerObject*, GameObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_playerWasTouchingObject_de3e689a_elf_va = 0x008746e4u;

using GJBaseGameLayer_playerWillSwitchMode_ade11170_fn = void (*)(GJBaseGameLayer*, PlayerObject*, GameObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_playerWillSwitchMode_ade11170_elf_va = 0x0088a16cu;

using GJBaseGameLayer_playExitDualEffect_72bb08c9_fn = void (*)(GJBaseGameLayer*, PlayerObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_playExitDualEffect_72bb08c9_elf_va = 0x0085a958u;

using GJBaseGameLayer_playFlashEffect_1990fe66_fn = void (*)(GJBaseGameLayer*, float, int, float);
inline constexpr std::uintptr_t GJBaseGameLayer_playFlashEffect_1990fe66_elf_va = 0x0086a9bcu;

using GJBaseGameLayer_playSpeedParticle_f0e1a81b_fn = void (*)(GJBaseGameLayer*, float);
inline constexpr std::uintptr_t GJBaseGameLayer_playSpeedParticle_f0e1a81b_elf_va = 0x00867c7cu;

using GJBaseGameLayer_positionUIObjects_62aa60a5_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_positionUIObjects_62aa60a5_elf_va = 0x00878604u;

using GJBaseGameLayer_prepareSavePositionObjects_5712c8e1_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_prepareSavePositionObjects_5712c8e1_elf_va = 0x00897100u;

using GJBaseGameLayer_prepareTransformParent_786dacd5_fn = void (*)(GJBaseGameLayer*, bool);
inline constexpr std::uintptr_t GJBaseGameLayer_prepareTransformParent_786dacd5_elf_va = 0x00862884u;

using GJBaseGameLayer_preResumeGame_2c96a077_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_preResumeGame_2c96a077_elf_va = 0x008660a4u;

using GJBaseGameLayer_processActivatedAudioTriggers_6d67545a_fn = void (*)(GJBaseGameLayer*, float);
inline constexpr std::uintptr_t GJBaseGameLayer_processActivatedAudioTriggers_6d67545a_elf_va = 0x0088d524u;

using GJBaseGameLayer_processAdvancedFollowActions_4c21de83_fn = void (*)(GJBaseGameLayer*, float);
inline constexpr std::uintptr_t GJBaseGameLayer_processAdvancedFollowActions_4c21de83_elf_va = 0x0089661cu;

using GJBaseGameLayer_processAreaActions_426cf715_fn = void (*)(GJBaseGameLayer*, float, bool);
inline constexpr std::uintptr_t GJBaseGameLayer_processAreaActions_426cf715_elf_va = 0x0089cdc4u;

using GJBaseGameLayer_processAreaVisualActions_361f65b6_fn = void (*)(GJBaseGameLayer*, float);
inline constexpr std::uintptr_t GJBaseGameLayer_processAreaVisualActions_361f65b6_elf_va = 0x0089e948u;

using GJBaseGameLayer_processCameraObject_00383f6b_fn = GameObject* (*)(GJBaseGameLayer*, GameObject*, PlayerObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_processCameraObject_00383f6b_elf_va = 0x008599fcu;

using GJBaseGameLayer_processCommands_946569aa_fn = void (*)(GJBaseGameLayer*, float, bool, bool);
inline constexpr std::uintptr_t GJBaseGameLayer_processCommands_946569aa_elf_va = 0x0088caa0u;

using GJBaseGameLayer_processDynamicObjectActions_81521ee8_fn = void (*)(GJBaseGameLayer*, int, float);
inline constexpr std::uintptr_t GJBaseGameLayer_processDynamicObjectActions_81521ee8_elf_va = 0x008797fcu;

using GJBaseGameLayer_processFollowActions_eb0629a2_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_processFollowActions_eb0629a2_elf_va = 0x00863b48u;

using GJBaseGameLayer_processItems_eb49f06d_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_processItems_eb49f06d_elf_va = 0x0085a468u;

using GJBaseGameLayer_processMoveActions_30bef97d_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_processMoveActions_30bef97d_elf_va = 0x00863088u;

using GJBaseGameLayer_processMoveActionsStep_b72fa66b_fn = void (*)(GJBaseGameLayer*, float, bool);
inline constexpr std::uintptr_t GJBaseGameLayer_processMoveActionsStep_b72fa66b_elf_va = 0x0089d1b4u;

using GJBaseGameLayer_processPlayerFollowActions_58842241_fn = void (*)(GJBaseGameLayer*, float);
inline constexpr std::uintptr_t GJBaseGameLayer_processPlayerFollowActions_58842241_elf_va = 0x0086328cu;

using GJBaseGameLayer_processQueuedAudioTriggers_19c1c44c_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_processQueuedAudioTriggers_19c1c44c_elf_va = 0x0088d474u;

using GJBaseGameLayer_processQueuedButtons_d916642c_fn = void (*)(GJBaseGameLayer*, float, bool);
inline constexpr std::uintptr_t GJBaseGameLayer_processQueuedButtons_d916642c_elf_va = 0x0088c9bcu;

using GJBaseGameLayer_processRotationActions_6b6ccbfc_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_processRotationActions_6b6ccbfc_elf_va = 0x0086e35cu;

using GJBaseGameLayer_processSFXObjects_abccf616_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_processSFXObjects_abccf616_elf_va = 0x00880ee4u;

using GJBaseGameLayer_processStateObjects_3cb4bbfa_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_processStateObjects_3cb4bbfa_elf_va = 0x0085b0d8u;

using GJBaseGameLayer_processTransformActions_46933504_fn = void (*)(GJBaseGameLayer*, bool);
inline constexpr std::uintptr_t GJBaseGameLayer_processTransformActions_46933504_elf_va = 0x0086ea88u;

using GJBaseGameLayer_queueButton_4e89fe3d_fn = void (*)(GJBaseGameLayer*, int, bool, bool, double);
inline constexpr std::uintptr_t GJBaseGameLayer_queueButton_4e89fe3d_elf_va = 0x00864054u;

using GJBaseGameLayer_queueTimeWarp_59550f35_fn = void (*)(GJBaseGameLayer*, float);
inline constexpr std::uintptr_t GJBaseGameLayer_queueTimeWarp_59550f35_elf_va = 0x0086609cu;

using GJBaseGameLayer_reAddToStickyGroup_17d61162_fn = void (*)(GJBaseGameLayer*, GameObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_reAddToStickyGroup_17d61162_elf_va = 0x00886ae0u;

using GJBaseGameLayer_recordAction_7e2a10c0_fn = void (*)(GJBaseGameLayer*, int, bool, bool);
inline constexpr std::uintptr_t GJBaseGameLayer_recordAction_7e2a10c0_elf_va = 0x00876874u;

using GJBaseGameLayer_refreshCounterLabels_a25a88fd_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_refreshCounterLabels_a25a88fd_elf_va = 0x00890200u;

using GJBaseGameLayer_refreshKeyframeAnims_bbf5b51b_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_refreshKeyframeAnims_bbf5b51b_elf_va = 0x008650b8u;

using GJBaseGameLayer_regenerateEnterEasingBuffers_d4f6d566_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_regenerateEnterEasingBuffers_d4f6d566_elf_va = 0x008852dcu;

using GJBaseGameLayer_registerStateObject_beca4c5f_fn = void (*)(GJBaseGameLayer*, EffectGameObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_registerStateObject_beca4c5f_elf_va = 0x008776d8u;

using GJBaseGameLayer_removeBackground_3263dd14_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_removeBackground_3263dd14_elf_va = 0x00856f90u;

using GJBaseGameLayer_removeCustomEnterEffects_fa48a076_fn = void (*)(GJBaseGameLayer*, int, bool);
inline constexpr std::uintptr_t GJBaseGameLayer_removeCustomEnterEffects_fa48a076_elf_va = 0x0086f984u;

using GJBaseGameLayer_removeFromGroupParents_659266d4_fn = void (*)(GJBaseGameLayer*, GameObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_removeFromGroupParents_659266d4_elf_va = 0x008602f4u;

using GJBaseGameLayer_removeFromGroups_5827930f_fn = void (*)(GJBaseGameLayer*, GameObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_removeFromGroups_5827930f_elf_va = 0x0085d250u;

using GJBaseGameLayer_removeFromStickyGroup_8f23b5f5_fn = void (*)(GJBaseGameLayer*, GameObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_removeFromStickyGroup_8f23b5f5_elf_va = 0x00886a4cu;

using GJBaseGameLayer_removeGroundLayer_33085152_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_removeGroundLayer_33085152_elf_va = 0x00857314u;

using GJBaseGameLayer_removeGroupParent_1fca188f_fn = void (*)(GJBaseGameLayer*, int);
inline constexpr std::uintptr_t GJBaseGameLayer_removeGroupParent_1fca188f_elf_va = 0x00860044u;

using GJBaseGameLayer_removeMiddleground_688a6c28_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_removeMiddleground_688a6c28_elf_va = 0x0085725cu;

using GJBaseGameLayer_removeObjectFromSection_b4f169c7_fn = void (*)(GJBaseGameLayer*, GameObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_removeObjectFromSection_b4f169c7_elf_va = 0x00860b54u;

using GJBaseGameLayer_removePlayer2_5800ed89_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_removePlayer2_5800ed89_elf_va = 0x0085a85cu;

using GJBaseGameLayer_removeReleasedButtons_8bc0bad8_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_removeReleasedButtons_8bc0bad8_elf_va = 0x00863f10u;

using GJBaseGameLayer_removeTemporaryParticles_805656fc_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_removeTemporaryParticles_805656fc_elf_va = 0x008888b4u;

using GJBaseGameLayer_reorderObjectSection_f8944e29_fn = void (*)(GJBaseGameLayer*, GameObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_reorderObjectSection_f8944e29_elf_va = 0x00860d08u;

using GJBaseGameLayer_resetActiveEnterEffects_a395b284_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_resetActiveEnterEffects_a395b284_elf_va = 0x0086f690u;

using GJBaseGameLayer_resetCamera_70e96708_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_resetCamera_70e96708_elf_va = 0x00880104u;

using GJBaseGameLayer_resetGradientLayers_15cea19c_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_resetGradientLayers_15cea19c_elf_va = 0x0085c810u;

using GJBaseGameLayer_resetGroupCounters_e1c665ea_fn = void (*)(GJBaseGameLayer*, bool);
inline constexpr std::uintptr_t GJBaseGameLayer_resetGroupCounters_e1c665ea_elf_va = 0x008659b0u;

using GJBaseGameLayer_resetLevelVariables_246d4627_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_resetLevelVariables_246d4627_elf_va = 0x0088a930u;

using GJBaseGameLayer_resetMoveOptimizedValue_93a041d9_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_resetMoveOptimizedValue_93a041d9_elf_va = 0x00863de8u;

using GJBaseGameLayer_resetPlayer_889ee5a9_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_resetPlayer_889ee5a9_elf_va = 0x0085fcc8u;

using GJBaseGameLayer_resetRecord_d5e8e1d4_fn = void (*)(GJBaseGameLayer*, int, bool);
inline constexpr std::uintptr_t GJBaseGameLayer_resetRecord_d5e8e1d4_elf_va = 0x0087aec8u;

using GJBaseGameLayer_resetRecordFull_ac62fb42_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_resetRecordFull_ac62fb42_elf_va = 0x00866534u;

using GJBaseGameLayer_resetSongTriggerValues_5ec77f91_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_resetSongTriggerValues_5ec77f91_elf_va = 0x0086fa7cu;

using GJBaseGameLayer_resetSpawnChannelIndex_3bcd1a71_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_resetSpawnChannelIndex_3bcd1a71_elf_va = 0x00884d90u;

using GJBaseGameLayer_resetStaticCamera_ce14a4de_fn = void (*)(GJBaseGameLayer*, bool, bool);
inline constexpr std::uintptr_t GJBaseGameLayer_resetStaticCamera_ce14a4de_elf_va = 0x0087d114u;

using GJBaseGameLayer_resetStoppedAreaObjects_18eaf20e_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_resetStoppedAreaObjects_18eaf20e_elf_va = 0x00861874u;

using GJBaseGameLayer_restoreAllUIObjects_8ec2b525_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_restoreAllUIObjects_8ec2b525_elf_va = 0x0087831cu;

using GJBaseGameLayer_restoreDefaultGameplayOffsetX_ba9ae1e3_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_restoreDefaultGameplayOffsetX_ba9ae1e3_elf_va = 0x00866078u;

using GJBaseGameLayer_restoreDefaultGameplayOffsetY_4ea95cba_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_restoreDefaultGameplayOffsetY_4ea95cba_elf_va = 0x00866090u;

using GJBaseGameLayer_rotateObject_d9c6e4a4_fn = void (*)(GJBaseGameLayer*, GameObject*, float);
inline constexpr std::uintptr_t GJBaseGameLayer_rotateObject_d9c6e4a4_elf_va = 0x00862808u;

using GJBaseGameLayer_setGroupParent_2fd6f34f_fn = void (*)(GJBaseGameLayer*, GameObject*, int);
inline constexpr std::uintptr_t GJBaseGameLayer_setGroupParent_2fd6f34f_elf_va = 0x00860114u;

using GJBaseGameLayer_setupLayers_9464d15e_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_setupLayers_9464d15e_elf_va = 0x0089ea34u;

using GJBaseGameLayer_setupLevelStart_c9efe895_fn = void (*)(GJBaseGameLayer*, LevelSettingsObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_setupLevelStart_c9efe895_elf_va = 0x0088a5d4u;

using GJBaseGameLayer_shakeCamera_dac8e296_fn = void (*)(GJBaseGameLayer*, float, float, float);
inline constexpr std::uintptr_t GJBaseGameLayer_shakeCamera_dac8e296_elf_va = 0x00866aa0u;

using GJBaseGameLayer_shouldExitHackedLevel_59fd054a_fn = bool (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_shouldExitHackedLevel_59fd054a_elf_va = 0x00856b08u;

using GJBaseGameLayer_shouldUseSubstepForButton_e4819fd2_fn = bool (*)(GJBaseGameLayer*, float);
inline constexpr std::uintptr_t GJBaseGameLayer_shouldUseSubstepForButton_e4819fd2_elf_va = 0x00864370u;

using GJBaseGameLayer_sortAllGroupsX_fd4ec43f_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_sortAllGroupsX_fd4ec43f_elf_va = 0x0085d800u;

using GJBaseGameLayer_sortGroups_31bbb851_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_sortGroups_31bbb851_elf_va = 0x00883400u;

using GJBaseGameLayer_sortSectionVector_68ec14bb_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_sortSectionVector_68ec14bb_elf_va = 0x00895d80u;

using GJBaseGameLayer_sortStickyGroups_a7f9e6e2_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_sortStickyGroups_a7f9e6e2_elf_va = 0x008605ccu;

using GJBaseGameLayer_spawnPlayer2_55728a36_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_spawnPlayer2_55728a36_elf_va = 0x0085a7d8u;

using GJBaseGameLayer_stopAllGroundActions_dbfa6f43_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_stopAllGroundActions_dbfa6f43_elf_va = 0x00859f58u;

using GJBaseGameLayer_stopCameraShake_d41b82b0_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_stopCameraShake_d41b82b0_elf_va = 0x00866b30u;

using GJBaseGameLayer_swapBackground_0ca08ea7_fn = void (*)(GJBaseGameLayer*, int);
inline constexpr std::uintptr_t GJBaseGameLayer_swapBackground_0ca08ea7_elf_va = 0x00858058u;

using GJBaseGameLayer_swapGround_306507ad_fn = void (*)(GJBaseGameLayer*, int);
inline constexpr std::uintptr_t GJBaseGameLayer_swapGround_306507ad_elf_va = 0x0085720cu;

using GJBaseGameLayer_swapMiddleground_020701db_fn = void (*)(GJBaseGameLayer*, int);
inline constexpr std::uintptr_t GJBaseGameLayer_swapMiddleground_020701db_elf_va = 0x0085810cu;

using GJBaseGameLayer_switchToFlyMode_3cf3b4ba_fn = void (*)(GJBaseGameLayer*, PlayerObject*, GameObject*, bool, int);
inline constexpr std::uintptr_t GJBaseGameLayer_switchToFlyMode_3cf3b4ba_elf_va = 0x00859c0cu;

using GJBaseGameLayer_syncBGTextures_c522daab_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_syncBGTextures_c522daab_elf_va = 0x008669dcu;

using GJBaseGameLayer_toggleAudioVisualizer_a5005b53_fn = void (*)(GJBaseGameLayer*, bool);
inline constexpr std::uintptr_t GJBaseGameLayer_toggleAudioVisualizer_a5005b53_elf_va = 0x0086be68u;

using GJBaseGameLayer_toggleDualMode_50a0e0b4_fn = void (*)(GJBaseGameLayer*, GameObject*, bool, PlayerObject*, bool);
inline constexpr std::uintptr_t GJBaseGameLayer_toggleDualMode_50a0e0b4_elf_va = 0x0088a348u;

using GJBaseGameLayer_toggleFlipped_d8419c96_fn = void (*)(GJBaseGameLayer*, bool, bool);
inline constexpr std::uintptr_t GJBaseGameLayer_toggleFlipped_d8419c96_elf_va = 0x0087d4acu;

using GJBaseGameLayer_toggleGroup_3496e19a_fn = void (*)(GJBaseGameLayer*, int, bool);
inline constexpr std::uintptr_t GJBaseGameLayer_toggleGroup_3496e19a_elf_va = 0x0085d490u;

using GJBaseGameLayer_toggleLockPlayer_63e2efe8_fn = void (*)(GJBaseGameLayer*, bool, bool);
inline constexpr std::uintptr_t GJBaseGameLayer_toggleLockPlayer_63e2efe8_elf_va = 0x00865cccu;

using GJBaseGameLayer_togglePlayerStreakBlend_87fd4735_fn = void (*)(GJBaseGameLayer*, bool, bool);
inline constexpr std::uintptr_t GJBaseGameLayer_togglePlayerStreakBlend_87fd4735_elf_va = 0x00865c74u;

using GJBaseGameLayer_togglePlayerVisibility_fad2a72e_fn = void (*)(GJBaseGameLayer*, bool);
inline constexpr std::uintptr_t GJBaseGameLayer_togglePlayerVisibility_fad2a72e_elf_va = 0x00865c3cu;

using GJBaseGameLayer_togglePlayerVisibility_dc34bd0b_fn = void (*)(GJBaseGameLayer*, bool, bool);
inline constexpr std::uintptr_t GJBaseGameLayer_togglePlayerVisibility_dc34bd0b_elf_va = 0x00865c14u;

using GJBaseGameLayer_triggerDynamicMoveCommand_684206f8_fn = void (*)(GJBaseGameLayer*, EffectGameObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_triggerDynamicMoveCommand_684206f8_elf_va = 0x00874d20u;

using GJBaseGameLayer_triggerGravityChange_87394303_fn = void (*)(GJBaseGameLayer*, EffectGameObject*, int);
inline constexpr std::uintptr_t GJBaseGameLayer_triggerGravityChange_87394303_elf_va = 0x0085d184u;

using GJBaseGameLayer_triggerMoveCommand_b1720187_fn = void (*)(GJBaseGameLayer*, EffectGameObject*);
inline constexpr std::uintptr_t GJBaseGameLayer_triggerMoveCommand_b1720187_elf_va = 0x00874e84u;

using GJBaseGameLayer_tryGetGroupParent_ddc5e572_fn = GameObject* (*)(GJBaseGameLayer*, int);
inline constexpr std::uintptr_t GJBaseGameLayer_tryGetGroupParent_ddc5e572_elf_va = 0x0085d8d8u;

using GJBaseGameLayer_tryGetMainObject_fa20d2c2_fn = GameObject* (*)(GJBaseGameLayer*, int);
inline constexpr std::uintptr_t GJBaseGameLayer_tryGetMainObject_fa20d2c2_elf_va = 0x0085d980u;

using GJBaseGameLayer_tryGetObject_68fa11b8_fn = GameObject* (*)(GJBaseGameLayer*, int);
inline constexpr std::uintptr_t GJBaseGameLayer_tryGetObject_68fa11b8_elf_va = 0x0085fc30u;

using GJBaseGameLayer_tryResumeAudio_a6c43ba8_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_tryResumeAudio_a6c43ba8_elf_va = 0x00866124u;

using GJBaseGameLayer_unlinkAllEvents_94a8af1b_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_unlinkAllEvents_94a8af1b_elf_va = 0x0086f9c8u;

using GJBaseGameLayer_updateAllObjectSection_a1fd757e_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_updateAllObjectSection_a1fd757e_elf_va = 0x00866960u;

using GJBaseGameLayer_updateAudioVisualizer_a48b4011_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_updateAudioVisualizer_a48b4011_elf_va = 0x0086bdacu;

using GJBaseGameLayer_updateBGArtSpeed_d06e7ede_fn = void (*)(GJBaseGameLayer*, float, float);
inline constexpr std::uintptr_t GJBaseGameLayer_updateBGArtSpeed_d06e7ede_elf_va = 0x00866d10u;

using GJBaseGameLayer_updateCamera_3269e91b_fn = void (*)(GJBaseGameLayer*, float);
inline constexpr std::uintptr_t GJBaseGameLayer_updateCamera_3269e91b_elf_va = 0x0087d8a8u;

using GJBaseGameLayer_updateCameraEdge_64e73b23_fn = void (*)(GJBaseGameLayer*, int, int);
inline constexpr std::uintptr_t GJBaseGameLayer_updateCameraEdge_64e73b23_elf_va = 0x00865eccu;

using GJBaseGameLayer_updateCameraMode_ed6efd4b_fn = void (*)(GJBaseGameLayer*, EffectGameObject*, bool);
inline constexpr std::uintptr_t GJBaseGameLayer_updateCameraMode_ed6efd4b_elf_va = 0x0087ff4cu;

using GJBaseGameLayer_updateCameraOffsetX_e0408293_fn = void (*)(GJBaseGameLayer*, float, float, int, float, int, int);
inline constexpr std::uintptr_t GJBaseGameLayer_updateCameraOffsetX_e0408293_elf_va = 0x0087d73cu;

using GJBaseGameLayer_updateCameraOffsetY_e5bef3b0_fn = void (*)(GJBaseGameLayer*, float, float, int, float, int, int);
inline constexpr std::uintptr_t GJBaseGameLayer_updateCameraOffsetY_e5bef3b0_elf_va = 0x0087d7b4u;

using GJBaseGameLayer_updateCollisionBlocks_7c4bf7ce_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_updateCollisionBlocks_7c4bf7ce_elf_va = 0x00860e4cu;

using GJBaseGameLayer_updateCounters_8eb56916_fn = void (*)(GJBaseGameLayer*, int, int);
inline constexpr std::uintptr_t GJBaseGameLayer_updateCounters_8eb56916_elf_va = 0x00890bc8u;

using GJBaseGameLayer_updateEnterEffects_274fd7c7_fn = void (*)(GJBaseGameLayer*, float);
inline constexpr std::uintptr_t GJBaseGameLayer_updateEnterEffects_274fd7c7_elf_va = 0x00858374u;

using GJBaseGameLayer_updateExtendedCollision_bbf6a9cf_fn = void (*)(GJBaseGameLayer*, GameObject*, bool);
inline constexpr std::uintptr_t GJBaseGameLayer_updateExtendedCollision_bbf6a9cf_elf_va = 0x00861610u;

using GJBaseGameLayer_updateExtraGameLayers_837f8775_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_updateExtraGameLayers_837f8775_elf_va = 0x0085cfb0u;

using GJBaseGameLayer_updateGameplayOffsetX_0b4327dc_fn = void (*)(GJBaseGameLayer*, int, bool);
inline constexpr std::uintptr_t GJBaseGameLayer_updateGameplayOffsetX_0b4327dc_elf_va = 0x0086606cu;

using GJBaseGameLayer_updateGameplayOffsetY_1ec4acec_fn = void (*)(GJBaseGameLayer*, int, bool);
inline constexpr std::uintptr_t GJBaseGameLayer_updateGameplayOffsetY_1ec4acec_elf_va = 0x00866084u;

using GJBaseGameLayer_updateGradientLayers_8cbb5ec5_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_updateGradientLayers_8cbb5ec5_elf_va = 0x0085db0cu;

using GJBaseGameLayer_updateGroundShadows_fb3f418f_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_updateGroundShadows_fb3f418f_elf_va = 0x00857428u;

using GJBaseGameLayer_updateGuideArt_db79ae6f_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_updateGuideArt_db79ae6f_elf_va = 0x0086a348u;

using GJBaseGameLayer_updateInternalCamOffsetX_128fff13_fn = void (*)(GJBaseGameLayer*, float, float, float);
inline constexpr std::uintptr_t GJBaseGameLayer_updateInternalCamOffsetX_128fff13_elf_va = 0x0087f960u;

using GJBaseGameLayer_updateInternalCamOffsetY_f58ea8bc_fn = void (*)(GJBaseGameLayer*, float, float, float);
inline constexpr std::uintptr_t GJBaseGameLayer_updateInternalCamOffsetY_f58ea8bc_elf_va = 0x0087f9d0u;

using GJBaseGameLayer_updateKeyframeOrder_54aec259_fn = void (*)(GJBaseGameLayer*, int);
inline constexpr std::uintptr_t GJBaseGameLayer_updateKeyframeOrder_54aec259_elf_va = 0x00864f18u;

using GJBaseGameLayer_updateLegacyLayerCapacity_3420626f_fn = void (*)(GJBaseGameLayer*, int, int, int, int);
inline constexpr std::uintptr_t GJBaseGameLayer_updateLegacyLayerCapacity_3420626f_elf_va = 0x00858258u;

using GJBaseGameLayer_updateLevelColors_717d814c_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_updateLevelColors_717d814c_elf_va = 0x00857d34u;

using GJBaseGameLayer_updateMaxGameplayY_80dea87d_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_updateMaxGameplayY_80dea87d_elf_va = 0x00866850u;

using GJBaseGameLayer_updateMGArtSpeed_ec0e96a0_fn = void (*)(GJBaseGameLayer*, float, float);
inline constexpr std::uintptr_t GJBaseGameLayer_updateMGArtSpeed_ec0e96a0_elf_va = 0x00866d48u;

using GJBaseGameLayer_updateMGOffsetY_b0de99ac_fn = void (*)(GJBaseGameLayer*, float, float, int, float, int, int);
inline constexpr std::uintptr_t GJBaseGameLayer_updateMGOffsetY_b0de99ac_elf_va = 0x0087d82cu;

using GJBaseGameLayer_updateParticles_1fb56b3f_fn = void (*)(GJBaseGameLayer*, float);
inline constexpr std::uintptr_t GJBaseGameLayer_updateParticles_1fb56b3f_elf_va = 0x00888994u;

using GJBaseGameLayer_updatePlatformerTime_886eee7b_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_updatePlatformerTime_886eee7b_elf_va = 0x0087a594u;

using GJBaseGameLayer_updatePlayerCollisionBlocks_9c53eaf3_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_updatePlayerCollisionBlocks_9c53eaf3_elf_va = 0x00860d40u;

using GJBaseGameLayer_updateProximityVolumeEffects_8d0aea49_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_updateProximityVolumeEffects_8d0aea49_elf_va = 0x00868dacu;

using GJBaseGameLayer_updateQueuedLabels_36902e8a_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_updateQueuedLabels_36902e8a_elf_va = 0x00865914u;

using GJBaseGameLayer_updateShaderLayer_ab1736d3_fn = void (*)(GJBaseGameLayer*, float);
inline constexpr std::uintptr_t GJBaseGameLayer_updateShaderLayer_ab1736d3_elf_va = 0x0085f1d8u;

using GJBaseGameLayer_updateSpecialGroupData_2ff5a2f9_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_updateSpecialGroupData_2ff5a2f9_elf_va = 0x00897f6cu;

using GJBaseGameLayer_updateSpecialLabels_3d6b3995_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_updateSpecialLabels_3d6b3995_elf_va = 0x0087a890u;

using GJBaseGameLayer_updateStaticCameraPosToGroup_696baabb_fn = void (*)(GJBaseGameLayer*, int, bool, bool, bool, float, float, int, float, bool, float);
inline constexpr std::uintptr_t GJBaseGameLayer_updateStaticCameraPosToGroup_696baabb_elf_va = 0x00880534u;

using GJBaseGameLayer_updateTimeMod_6ea70c5e_fn = void (*)(GJBaseGameLayer*, float, bool, bool);
inline constexpr std::uintptr_t GJBaseGameLayer_updateTimeMod_6ea70c5e_elf_va = 0x0085b220u;

using GJBaseGameLayer_updateTimerLabels_82e3e72e_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_updateTimerLabels_82e3e72e_elf_va = 0x0088fd88u;

using GJBaseGameLayer_updateZoom_efc38b75_fn = void (*)(GJBaseGameLayer*, float, float, int, float, int, int);
inline constexpr std::uintptr_t GJBaseGameLayer_updateZoom_efc38b75_elf_va = 0x0087fff8u;

using GJBaseGameLayer_visitWithColorFlash_18010f69_fn = void (*)(GJBaseGameLayer*);
inline constexpr std::uintptr_t GJBaseGameLayer_visitWithColorFlash_18010f69_elf_va = 0x0086aa5cu;

using PlayerCheckpoint_init_028b9ad9_fn = bool (*)(PlayerCheckpoint*);
inline constexpr std::uintptr_t PlayerCheckpoint_init_028b9ad9_elf_va = 0x005e5c70u;

using PlayerObject_update_581fc12e_fn = void (*)(PlayerObject*, float);
inline constexpr std::uintptr_t PlayerObject_update_581fc12e_elf_va = 0x0063f4d8u;

using PlayerObject_setScaleX_5dec707a_fn = void (*)(PlayerObject*, float);
inline constexpr std::uintptr_t PlayerObject_setScaleX_5dec707a_elf_va = 0x00620e4cu;

using PlayerObject_setScaleY_559ff4f3_fn = void (*)(PlayerObject*, float);
inline constexpr std::uintptr_t PlayerObject_setScaleY_559ff4f3_elf_va = 0x00620e50u;

using PlayerObject_setScale_71ddb967_fn = void (*)(PlayerObject*, float);
inline constexpr std::uintptr_t PlayerObject_setScale_71ddb967_elf_va = 0x00620e54u;

using PlayerObject_setVisible_00ea1aeb_fn = void (*)(PlayerObject*, bool);
inline constexpr std::uintptr_t PlayerObject_setVisible_00ea1aeb_elf_va = 0x00620e58u;

using PlayerObject_setRotation_0c5c83be_fn = void (*)(PlayerObject*, float);
inline constexpr std::uintptr_t PlayerObject_setRotation_0c5c83be_elf_va = 0x00620dd8u;

using PlayerObject_setFlipX_8374fb20_fn = void (*)(PlayerObject*, bool);
inline constexpr std::uintptr_t PlayerObject_setFlipX_8374fb20_elf_va = 0x00620ddcu;

using PlayerObject_setFlipY_fbc56b0e_fn = void (*)(PlayerObject*, bool);
inline constexpr std::uintptr_t PlayerObject_setFlipY_fbc56b0e_elf_va = 0x00620e48u;

using PlayerObject_resetObject_767c133d_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_resetObject_767c133d_elf_va = 0x006322fcu;

using PlayerObject_getObjectRotation_ff6d6e1f_fn = float (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_getObjectRotation_ff6d6e1f_elf_va = 0x006208d0u;

using PlayerObject_activateStreak_55da0828_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_activateStreak_55da0828_elf_va = 0x006295b0u;

using PlayerObject_addAllParticles_eeb6f994_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_addAllParticles_eeb6f994_elf_va = 0x00622844u;

using PlayerObject_animatePlatformerJump_b75eb5ce_fn = void (*)(PlayerObject*, float);
inline constexpr std::uintptr_t PlayerObject_animatePlatformerJump_b75eb5ce_elf_va = 0x00626688u;

using PlayerObject_boostPlayer_0de112a1_fn = void (*)(PlayerObject*, float);
inline constexpr std::uintptr_t PlayerObject_boostPlayer_0de112a1_elf_va = 0x006293d4u;

using PlayerObject_bumpPlayer_940e56f7_fn = void (*)(PlayerObject*, float, int, bool, GameObject*);
inline constexpr std::uintptr_t PlayerObject_bumpPlayer_940e56f7_elf_va = 0x00637360u;

using PlayerObject_canStickToGround_c68f54db_fn = bool (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_canStickToGround_c68f54db_elf_va = 0x00625398u;

using PlayerObject_checkSnapJumpToObject_828aceef_fn = void (*)(PlayerObject*, GameObject*);
inline constexpr std::uintptr_t PlayerObject_checkSnapJumpToObject_828aceef_elf_va = 0x00623fa4u;

using PlayerObject_collidedWithObject_e9bc7b62_fn = bool (*)(PlayerObject*, float, GameObject*);
inline constexpr std::uintptr_t PlayerObject_collidedWithObject_e9bc7b62_elf_va = 0x00638880u;

using PlayerObject_collidedWithSlope_c23e510c_fn = void (*)(PlayerObject*, float, GameObject*, bool);
inline constexpr std::uintptr_t PlayerObject_collidedWithSlope_c23e510c_elf_va = 0x00638998u;

using PlayerObject_collidedWithSlopeInternal_db8e8376_fn = void (*)(PlayerObject*, float, GameObject*, bool);
inline constexpr std::uintptr_t PlayerObject_collidedWithSlopeInternal_db8e8376_elf_va = 0x006374a8u;

using PlayerObject_convertToClosestRotation_f024f1b7_fn = float (*)(PlayerObject*, float);
inline constexpr std::uintptr_t PlayerObject_convertToClosestRotation_f024f1b7_elf_va = 0x006253e0u;

using PlayerObject_copyAttributes_8806873a_fn = void (*)(PlayerObject*, PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_copyAttributes_8806873a_elf_va = 0x00631cb4u;

using PlayerObject_createFadeOutDartStreak_886e2957_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_createFadeOutDartStreak_886e2957_elf_va = 0x00623e94u;

using PlayerObject_createRobot_44452a5a_fn = void (*)(PlayerObject*, int);
inline constexpr std::uintptr_t PlayerObject_createRobot_44452a5a_elf_va = 0x0062213cu;

using PlayerObject_createSpider_f43b956a_fn = void (*)(PlayerObject*, int);
inline constexpr std::uintptr_t PlayerObject_createSpider_f43b956a_elf_va = 0x006224acu;

using PlayerObject_deactivateParticle_fc599334_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_deactivateParticle_fc599334_elf_va = 0x00620a9cu;

using PlayerObject_deactivateStreak_0cfce039_fn = void (*)(PlayerObject*, bool);
inline constexpr std::uintptr_t PlayerObject_deactivateStreak_0cfce039_elf_va = 0x006299a0u;

using PlayerObject_destroyFromHitHead_707c3106_fn = bool (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_destroyFromHitHead_707c3106_elf_va = 0x00626c68u;

using PlayerObject_didHitHead_eca3e134_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_didHitHead_eca3e134_elf_va = 0x0062ea28u;

using PlayerObject_disableCustomGlowColor_5334c720_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_disableCustomGlowColor_5334c720_elf_va = 0x006273f4u;

using PlayerObject_disablePlayerControls_52e7cced_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_disablePlayerControls_52e7cced_elf_va = 0x0063b878u;

using PlayerObject_disableSwingFire_858a11a9_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_disableSwingFire_858a11a9_elf_va = 0x006263ccu;

using PlayerObject_doReversePlayer_8cfa49be_fn = void (*)(PlayerObject*, bool);
inline constexpr std::uintptr_t PlayerObject_doReversePlayer_8cfa49be_elf_va = 0x0062a2c4u;

using PlayerObject_enablePlayerControls_218f5b1e_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_enablePlayerControls_218f5b1e_elf_va = 0x0063cb68u;

using PlayerObject_exitPlatformerAnimateJump_fe33f403_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_exitPlatformerAnimateJump_fe33f403_elf_va = 0x00622d14u;

using PlayerObject_fadeOutStreak2_45dbbf2c_fn = void (*)(PlayerObject*, float);
inline constexpr std::uintptr_t PlayerObject_fadeOutStreak2_45dbbf2c_elf_va = 0x00629918u;

using PlayerObject_flipGravity_5a977c2f_fn = void (*)(PlayerObject*, bool, bool);
inline constexpr std::uintptr_t PlayerObject_flipGravity_5a977c2f_elf_va = 0x0062e7d8u;

using PlayerObject_flipMod_cb1960be_fn = int (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_flipMod_cb1960be_elf_va = 0x00623f90u;

using PlayerObject_gameEventTriggered_16a11244_fn = void (*)(PlayerObject*, int, int);
inline constexpr std::uintptr_t PlayerObject_gameEventTriggered_16a11244_elf_va = 0x00623f78u;

using PlayerObject_getCurrentXVelocity_278fb9b4_fn = double (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_getCurrentXVelocity_278fb9b4_elf_va = 0x00622b1cu;

using PlayerObject_getModifiedSlopeYVel_4f64c21a_fn = float (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_getModifiedSlopeYVel_4f64c21a_elf_va = 0x00623198u;

using PlayerObject_getOldPosition_698d9eee_fn = float (*)(PlayerObject*, float);
inline constexpr std::uintptr_t PlayerObject_getOldPosition_698d9eee_elf_va = 0x00622bd0u;

using PlayerObject_getYVelocity_fedc8931_fn = double (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_getYVelocity_fedc8931_elf_va = 0x00622b08u;

using PlayerObject_gravityDown_c65fde0b_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_gravityDown_c65fde0b_elf_va = 0x0062e570u;

using PlayerObject_gravityUp_2321e264_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_gravityUp_2321e264_elf_va = 0x0062e550u;

using PlayerObject_handlePlayerCommand_0de43f96_fn = void (*)(PlayerObject*, int);
inline constexpr std::uintptr_t PlayerObject_handlePlayerCommand_0de43f96_elf_va = 0x00622ee4u;

using PlayerObject_handleRotatedSlopeCollision_5c2ecd12_fn = void (*)(PlayerObject*, float, GameObject*, bool);
inline constexpr std::uintptr_t PlayerObject_handleRotatedSlopeCollision_5c2ecd12_elf_va = 0x00638904u;

using PlayerObject_hardFlipGravity_a5f65dac_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_hardFlipGravity_a5f65dac_elf_va = 0x0062e9e4u;

using PlayerObject_hitGround_51a8976d_fn = void (*)(PlayerObject*, GameObject*, bool);
inline constexpr std::uintptr_t PlayerObject_hitGround_51a8976d_elf_va = 0x0062cfd0u;

using PlayerObject_hitGroundNoJump_af5b8b19_fn = void (*)(PlayerObject*, GameObject*, bool);
inline constexpr std::uintptr_t PlayerObject_hitGroundNoJump_af5b8b19_elf_va = 0x0062d670u;

using PlayerObject_incrementJumps_db6c47f1_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_incrementJumps_db6c47f1_elf_va = 0x00622cdcu;

using PlayerObject_isBoostValid_29976d78_fn = bool (*)(PlayerObject*, float);
inline constexpr std::uintptr_t PlayerObject_isBoostValid_29976d78_elf_va = 0x00623148u;

using PlayerObject_isFlying_ef2bd954_fn = bool (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_isFlying_ef2bd954_elf_va = 0x006253bcu;

using PlayerObject_isInBasicMode_f1acbd69_fn = bool (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_isInBasicMode_f1acbd69_elf_va = 0x00626c20u;

using PlayerObject_isInNormalMode_325832a2_fn = bool (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_isInNormalMode_325832a2_elf_va = 0x00626638u;

using PlayerObject_isSafeFlip_13bd0ade_fn = bool (*)(PlayerObject*, float);
inline constexpr std::uintptr_t PlayerObject_isSafeFlip_13bd0ade_elf_va = 0x00629aa0u;

using PlayerObject_isSafeHeadTest_e23d245f_fn = bool (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_isSafeHeadTest_e23d245f_elf_va = 0x00629b24u;

using PlayerObject_isSafeMode_1b1a417c_fn = bool (*)(PlayerObject*, float);
inline constexpr std::uintptr_t PlayerObject_isSafeMode_1b1a417c_elf_va = 0x00629af8u;

using PlayerObject_isSafeSpiderFlip_2c6e1595_fn = bool (*)(PlayerObject*, float);
inline constexpr std::uintptr_t PlayerObject_isSafeSpiderFlip_2c6e1595_elf_va = 0x00629accu;

using PlayerObject_levelFlipFinished_1d93e344_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_levelFlipFinished_1d93e344_elf_va = 0x0062a238u;

using PlayerObject_levelFlipping_2cfb3f0b_fn = bool (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_levelFlipping_2cfb3f0b_elf_va = 0x00626454u;

using PlayerObject_levelWillFlip_b214c7d5_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_levelWillFlip_b214c7d5_elf_va = 0x00629a14u;

using PlayerObject_loadFromCheckpoint_5ef6f1f4_fn = void (*)(PlayerObject*, PlayerCheckpoint*);
inline constexpr std::uintptr_t PlayerObject_loadFromCheckpoint_5ef6f1f4_elf_va = 0x0063af80u;

using PlayerObject_lockPlayer_c68c1200_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_lockPlayer_c68c1200_elf_va = 0x0063b7fcu;

using PlayerObject_modeDidChange_2e5a793c_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_modeDidChange_2e5a793c_elf_va = 0x00626bfcu;

using PlayerObject_performSlideCheck_c2b88721_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_performSlideCheck_c2b88721_elf_va = 0x00623218u;

using PlayerObject_placeStreakPoint_9ffa923c_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_placeStreakPoint_9ffa923c_elf_va = 0x0062a060u;

using PlayerObject_playBurstEffect_51ca96d0_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_playBurstEffect_51ca96d0_elf_va = 0x00626598u;

using PlayerObject_playCompleteEffect_9ea36e1b_fn = void (*)(PlayerObject*, bool, bool);
inline constexpr std::uintptr_t PlayerObject_playCompleteEffect_9ea36e1b_elf_va = 0x00a26a44u;

using PlayerObject_playDeathEffect_6def8d0b_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_playDeathEffect_6def8d0b_elf_va = 0x00a27a50u;

using PlayerObject_playDynamicSpiderRun_6ff5003a_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_playDynamicSpiderRun_6ff5003a_elf_va = 0x0062adf8u;

using PlayerObject_playerDestroyed_93aec850_fn = void (*)(PlayerObject*, bool);
inline constexpr std::uintptr_t PlayerObject_playerDestroyed_93aec850_elf_va = 0x0062cee0u;

using PlayerObject_playerIsFalling_ad9a419c_fn = bool (*)(PlayerObject*, float);
inline constexpr std::uintptr_t PlayerObject_playerIsFalling_ad9a419c_elf_va = 0x006252d0u;

using PlayerObject_playerIsFallingBugged_f9ee4a9a_fn = bool (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_playerIsFallingBugged_f9ee4a9a_elf_va = 0x00625304u;

using PlayerObject_playerIsMovingUp_2af2fc11_fn = bool (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_playerIsMovingUp_2af2fc11_elf_va = 0x0062537cu;

using PlayerObject_playerTeleported_e190dc33_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_playerTeleported_e190dc33_elf_va = 0x0062ad90u;

using PlayerObject_playingEndEffect_6b6d6537_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_playingEndEffect_6b6d6537_elf_va = 0x00628db0u;

using PlayerObject_playSpawnEffect_23cb0a68_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_playSpawnEffect_23cb0a68_elf_va = 0x00623858u;

using PlayerObject_postCollision_b61be4e1_fn = void (*)(PlayerObject*, float, bool);
inline constexpr std::uintptr_t PlayerObject_postCollision_b61be4e1_elf_va = 0x006389b0u;

using PlayerObject_preCollision_20d3756e_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_preCollision_20d3756e_elf_va = 0x00633130u;

using PlayerObject_preSlopeCollision_9de74420_fn = bool (*)(PlayerObject*, float, GameObject*);
inline constexpr std::uintptr_t PlayerObject_preSlopeCollision_9de74420_elf_va = 0x00633270u;

using PlayerObject_propellPlayer_095262be_fn = void (*)(PlayerObject*, float, bool, int);
inline constexpr std::uintptr_t PlayerObject_propellPlayer_095262be_elf_va = 0x00629690u;

using PlayerObject_pushDown_dbc1c86b_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_pushDown_dbc1c86b_elf_va = 0x00629b94u;

using PlayerObject_pushPlayer_008144e0_fn = void (*)(PlayerObject*, float);
inline constexpr std::uintptr_t PlayerObject_pushPlayer_008144e0_elf_va = 0x0062901cu;

using PlayerObject_redirectDash_89b9c8e0_fn = void (*)(PlayerObject*, float);
inline constexpr std::uintptr_t PlayerObject_redirectDash_89b9c8e0_elf_va = 0x0062a520u;

using PlayerObject_redirectPlayerForce_507241dd_fn = void (*)(PlayerObject*, float, float, float, float);
inline constexpr std::uintptr_t PlayerObject_redirectPlayerForce_507241dd_elf_va = 0x006291d4u;

using PlayerObject_releaseAllButtons_cd5dd144_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_releaseAllButtons_cd5dd144_elf_va = 0x0063af3cu;

using PlayerObject_removeAllParticles_6952578c_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_removeAllParticles_6952578c_elf_va = 0x00622994u;

using PlayerObject_removePendingCheckpoint_da38f9f7_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_removePendingCheckpoint_da38f9f7_elf_va = 0x0062e240u;

using PlayerObject_removePlacedCheckpoint_360fb478_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_removePlacedCheckpoint_360fb478_elf_va = 0x00623d74u;

using PlayerObject_resetAllParticles_7fd1f942_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_resetAllParticles_7fd1f942_elf_va = 0x00622c44u;

using PlayerObject_resetCollisionLog_250ec92c_fn = void (*)(PlayerObject*, bool);
inline constexpr std::uintptr_t PlayerObject_resetCollisionLog_250ec92c_elf_va = 0x00622ef8u;

using PlayerObject_resetCollisionValues_75086c8b_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_resetCollisionValues_75086c8b_elf_va = 0x006232e4u;

using PlayerObject_resetPlayerIcon_67f1fecd_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_resetPlayerIcon_67f1fecd_elf_va = 0x00629e98u;

using PlayerObject_resetStateVariables_7f654a1b_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_resetStateVariables_7f654a1b_elf_va = 0x00632260u;

using PlayerObject_resetStreak_db1c2638_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_resetStreak_db1c2638_elf_va = 0x00626480u;

using PlayerObject_resetTouchedRings_6d429d4f_fn = void (*)(PlayerObject*, bool);
inline constexpr std::uintptr_t PlayerObject_resetTouchedRings_6d429d4f_elf_va = 0x00623dc4u;

using PlayerObject_reverseMod_853267d1_fn = int (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_reverseMod_853267d1_elf_va = 0x0062447cu;

using PlayerObject_reversePlayer_6176d2cd_fn = void (*)(PlayerObject*, EffectGameObject*);
inline constexpr std::uintptr_t PlayerObject_reversePlayer_6176d2cd_elf_va = 0x0062a40cu;

using PlayerObject_rotateGameplay_19337abd_fn = void (*)(PlayerObject*, int, int, bool, float, float, bool, bool);
inline constexpr std::uintptr_t PlayerObject_rotateGameplay_19337abd_elf_va = 0x00630508u;

using PlayerObject_rotateGameplayObject_b099e2cf_fn = void (*)(PlayerObject*, GameObject*);
inline constexpr std::uintptr_t PlayerObject_rotateGameplayObject_b099e2cf_elf_va = 0x0063393cu;

using PlayerObject_rotateGameplayOnly_3d15e408_fn = void (*)(PlayerObject*, bool);
inline constexpr std::uintptr_t PlayerObject_rotateGameplayOnly_3d15e408_elf_va = 0x00626bf4u;

using PlayerObject_rotatePreSlopeObjects_e39d8af1_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_rotatePreSlopeObjects_e39d8af1_elf_va = 0x00633ba0u;

using PlayerObject_runBallRotation_029b5d42_fn = void (*)(PlayerObject*, float);
inline constexpr std::uintptr_t PlayerObject_runBallRotation_029b5d42_elf_va = 0x00624490u;

using PlayerObject_runBallRotation2_6357d450_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_runBallRotation2_6357d450_elf_va = 0x006245c8u;

using PlayerObject_runNormalRotation_92ef1d0c_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_runNormalRotation_92ef1d0c_elf_va = 0x006255ecu;

using PlayerObject_runNormalRotation_f0427079_fn = void (*)(PlayerObject*, bool, float);
inline constexpr std::uintptr_t PlayerObject_runNormalRotation_f0427079_elf_va = 0x006254e0u;

using PlayerObject_saveToCheckpoint_7f3d4207_fn = void (*)(PlayerObject*, PlayerCheckpoint*);
inline constexpr std::uintptr_t PlayerObject_saveToCheckpoint_7f3d4207_elf_va = 0x0063a210u;

using PlayerObject_setupStreak_b7fa6fbd_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_setupStreak_b7fa6fbd_elf_va = 0x0063d0f8u;

using PlayerObject_spawnCircle_0b89aa8a_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_spawnCircle_0b89aa8a_elf_va = 0x00620facu;

using PlayerObject_spawnCircle2_4911f7e7_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_spawnCircle2_4911f7e7_elf_va = 0x00623954u;

using PlayerObject_spawnDualCircle_886426a2_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_spawnDualCircle_886426a2_elf_va = 0x00623c70u;

using PlayerObject_spawnFromPlayer_f310c342_fn = void (*)(PlayerObject*, PlayerObject*, bool);
inline constexpr std::uintptr_t PlayerObject_spawnFromPlayer_f310c342_elf_va = 0x00631e54u;

using PlayerObject_spawnScaleCircle_a29860a4_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_spawnScaleCircle_a29860a4_elf_va = 0x00623b30u;

using PlayerObject_specialGroundHit_8cf83171_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_specialGroundHit_8cf83171_elf_va = 0x00629bc4u;

using PlayerObject_speedDown_5a2d70f2_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_speedDown_5a2d70f2_elf_va = 0x0062e5b0u;

using PlayerObject_speedUp_c00bbd0f_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_speedUp_c00bbd0f_elf_va = 0x0062e590u;

using PlayerObject_spiderTestJump_21fd49bd_fn = void (*)(PlayerObject*, bool);
inline constexpr std::uintptr_t PlayerObject_spiderTestJump_21fd49bd_elf_va = 0x00634b88u;

using PlayerObject_spiderTestJumpInternal_b7eeb5f5_fn = void (*)(PlayerObject*, bool);
inline constexpr std::uintptr_t PlayerObject_spiderTestJumpInternal_b7eeb5f5_elf_va = 0x00633ef4u;

using PlayerObject_spiderTestJumpX_11614843_fn = void (*)(PlayerObject*, bool);
inline constexpr std::uintptr_t PlayerObject_spiderTestJumpX_11614843_elf_va = 0x00636864u;

using PlayerObject_spiderTestJumpY_212cfc86_fn = void (*)(PlayerObject*, bool);
inline constexpr std::uintptr_t PlayerObject_spiderTestJumpY_212cfc86_elf_va = 0x00635d68u;

using PlayerObject_stopBurstEffect_57387922_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_stopBurstEffect_57387922_elf_va = 0x00620accu;

using PlayerObject_stopDashing_c0023c76_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_stopDashing_c0023c76_elf_va = 0x0062c8d8u;

using PlayerObject_stopParticles_79d589fc_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_stopParticles_79d589fc_elf_va = 0x00622ca0u;

using PlayerObject_stopPlatformerJumpAnimation_c0d525eb_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_stopPlatformerJumpAnimation_c0d525eb_elf_va = 0x00622e20u;

using PlayerObject_stopStreak2_513042da_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_stopStreak2_513042da_elf_va = 0x00629a5cu;

using PlayerObject_testForMoving_cbb34547_fn = bool (*)(PlayerObject*, float, GameObject*);
inline constexpr std::uintptr_t PlayerObject_testForMoving_cbb34547_elf_va = 0x00623000u;

using PlayerObject_toggleBirdMode_d06b9bdd_fn = void (*)(PlayerObject*, bool, bool);
inline constexpr std::uintptr_t PlayerObject_toggleBirdMode_d06b9bdd_elf_va = 0x00631214u;

using PlayerObject_toggleDartMode_2c0d3cef_fn = void (*)(PlayerObject*, bool, bool);
inline constexpr std::uintptr_t PlayerObject_toggleDartMode_2c0d3cef_elf_va = 0x006314a8u;

using PlayerObject_toggleFlyMode_a1628a2f_fn = void (*)(PlayerObject*, bool, bool);
inline constexpr std::uintptr_t PlayerObject_toggleFlyMode_a1628a2f_elf_va = 0x00630f50u;

using PlayerObject_togglePlatformerMode_21354b5d_fn = void (*)(PlayerObject*, bool);
inline constexpr std::uintptr_t PlayerObject_togglePlatformerMode_21354b5d_elf_va = 0x00622134u;

using PlayerObject_togglePlayerScale_10ffd7e9_fn = void (*)(PlayerObject*, bool, bool);
inline constexpr std::uintptr_t PlayerObject_togglePlayerScale_10ffd7e9_elf_va = 0x0062dcc4u;

using PlayerObject_toggleRobotMode_9e713631_fn = void (*)(PlayerObject*, bool, bool);
inline constexpr std::uintptr_t PlayerObject_toggleRobotMode_9e713631_elf_va = 0x00631898u;

using PlayerObject_toggleRollMode_210d8761_fn = void (*)(PlayerObject*, bool, bool);
inline constexpr std::uintptr_t PlayerObject_toggleRollMode_210d8761_elf_va = 0x0063173cu;

using PlayerObject_toggleSpiderMode_3542c87f_fn = void (*)(PlayerObject*, bool, bool);
inline constexpr std::uintptr_t PlayerObject_toggleSpiderMode_3542c87f_elf_va = 0x00630bb4u;

using PlayerObject_toggleSwingMode_c502a4f2_fn = void (*)(PlayerObject*, bool, bool);
inline constexpr std::uintptr_t PlayerObject_toggleSwingMode_c502a4f2_elf_va = 0x00630828u;

using PlayerObject_toggleVisibility_ba490559_fn = void (*)(PlayerObject*, bool);
inline constexpr std::uintptr_t PlayerObject_toggleVisibility_ba490559_elf_va = 0x0062a110u;

using PlayerObject_touchedObject_525bcd68_fn = void (*)(PlayerObject*, GameObject*);
inline constexpr std::uintptr_t PlayerObject_touchedObject_525bcd68_elf_va = 0x0063a9e8u;

using PlayerObject_tryPlaceCheckpoint_4dc7e202_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_tryPlaceCheckpoint_4dc7e202_elf_va = 0x0062e290u;

using PlayerObject_unrotateGameplayObject_aac722c7_fn = void (*)(PlayerObject*, GameObject*);
inline constexpr std::uintptr_t PlayerObject_unrotateGameplayObject_aac722c7_elf_va = 0x00633c78u;

using PlayerObject_unrotatePreSlopeObjects_972e20e9_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_unrotatePreSlopeObjects_972e20e9_elf_va = 0x00633ebcu;

using PlayerObject_updateCheckpointMode_bf6faa36_fn = void (*)(PlayerObject*, bool);
inline constexpr std::uintptr_t PlayerObject_updateCheckpointMode_bf6faa36_elf_va = 0x0062e238u;

using PlayerObject_updateCheckpointTest_53036a87_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_updateCheckpointTest_53036a87_elf_va = 0x0062e478u;

using PlayerObject_updateCollideBottom_df826ff0_fn = void (*)(PlayerObject*, float, GameObject*);
inline constexpr std::uintptr_t PlayerObject_updateCollideBottom_df826ff0_elf_va = 0x0062332cu;

using PlayerObject_updateCollideLeft_7208b6e4_fn = void (*)(PlayerObject*, float, GameObject*);
inline constexpr std::uintptr_t PlayerObject_updateCollideLeft_7208b6e4_elf_va = 0x006233ecu;

using PlayerObject_updateCollideRight_48c6d965_fn = void (*)(PlayerObject*, float, GameObject*);
inline constexpr std::uintptr_t PlayerObject_updateCollideRight_48c6d965_elf_va = 0x00623454u;

using PlayerObject_updateCollideTop_ec6bad8d_fn = void (*)(PlayerObject*, float, GameObject*);
inline constexpr std::uintptr_t PlayerObject_updateCollideTop_ec6bad8d_elf_va = 0x0062338cu;

using PlayerObject_updateDashAnimation_4d586207_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_updateDashAnimation_4d586207_elf_va = 0x00623658u;

using PlayerObject_updateDashArt_a15d7609_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_updateDashArt_a15d7609_elf_va = 0x00625dc0u;

using PlayerObject_updateGlowColor_7fa7b140_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_updateGlowColor_7fa7b140_elf_va = 0x006273fcu;

using PlayerObject_updateInternalActions_3c290edd_fn = void (*)(PlayerObject*, float);
inline constexpr std::uintptr_t PlayerObject_updateInternalActions_3c290edd_elf_va = 0x00631f4cu;

using PlayerObject_updateJump_cecbea48_fn = void (*)(PlayerObject*, float);
inline constexpr std::uintptr_t PlayerObject_updateJump_cecbea48_elf_va = 0x00634c40u;

using PlayerObject_updateJumpVariables_d264e09b_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_updateJumpVariables_d264e09b_elf_va = 0x0062e528u;

using PlayerObject_updateLastGroundObject_290f22a2_fn = void (*)(PlayerObject*, GameObject*);
inline constexpr std::uintptr_t PlayerObject_updateLastGroundObject_290f22a2_elf_va = 0x006232fcu;

using PlayerObject_updateMove_33f8f37d_fn = void (*)(PlayerObject*, float);
inline constexpr std::uintptr_t PlayerObject_updateMove_33f8f37d_elf_va = 0x0062b290u;

using PlayerObject_updatePlayerArt_8b8a8f13_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_updatePlayerArt_8b8a8f13_elf_va = 0x0062683cu;

using PlayerObject_updatePlayerBirdFrame_fdb17699_fn = void (*)(PlayerObject*, int);
inline constexpr std::uintptr_t PlayerObject_updatePlayerBirdFrame_fdb17699_elf_va = 0x0062897cu;

using PlayerObject_updatePlayerDartFrame_b50be15f_fn = void (*)(PlayerObject*, int);
inline constexpr std::uintptr_t PlayerObject_updatePlayerDartFrame_b50be15f_elf_va = 0x0062816cu;

using PlayerObject_updatePlayerFrame_af01f783_fn = void (*)(PlayerObject*, int);
inline constexpr std::uintptr_t PlayerObject_updatePlayerFrame_af01f783_elf_va = 0x00627a68u;

using PlayerObject_updatePlayerGlow_2ebc162e_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_updatePlayerGlow_2ebc162e_elf_va = 0x00629c90u;

using PlayerObject_updatePlayerJetpackFrame_30f1f90c_fn = void (*)(PlayerObject*, int);
inline constexpr std::uintptr_t PlayerObject_updatePlayerJetpackFrame_30f1f90c_elf_va = 0x00628724u;

using PlayerObject_updatePlayerRobotFrame_cd4ff2ee_fn = void (*)(PlayerObject*, int);
inline constexpr std::uintptr_t PlayerObject_updatePlayerRobotFrame_cd4ff2ee_elf_va = 0x00627920u;

using PlayerObject_updatePlayerRollFrame_dc3b12e0_fn = void (*)(PlayerObject*, int);
inline constexpr std::uintptr_t PlayerObject_updatePlayerRollFrame_dc3b12e0_elf_va = 0x00627cc4u;

using PlayerObject_updatePlayerScale_751d86e3_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_updatePlayerScale_751d86e3_elf_va = 0x00629c40u;

using PlayerObject_updatePlayerShipFrame_0d82afe8_fn = void (*)(PlayerObject*, int);
inline constexpr std::uintptr_t PlayerObject_updatePlayerShipFrame_0d82afe8_elf_va = 0x006284ccu;

using PlayerObject_updatePlayerSpiderFrame_24356e4a_fn = void (*)(PlayerObject*, int);
inline constexpr std::uintptr_t PlayerObject_updatePlayerSpiderFrame_24356e4a_elf_va = 0x00627940u;

using PlayerObject_updatePlayerSwingFrame_7d90b669_fn = void (*)(PlayerObject*, int);
inline constexpr std::uintptr_t PlayerObject_updatePlayerSwingFrame_7d90b669_elf_va = 0x00627f14u;

using PlayerObject_updateRobotAnimationSpeed_05313484_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_updateRobotAnimationSpeed_05313484_elf_va = 0x0062d6b4u;

using PlayerObject_updateRotation_d9abb8e4_fn = void (*)(PlayerObject*, float);
inline constexpr std::uintptr_t PlayerObject_updateRotation_d9abb8e4_elf_va = 0x00625c20u;

using PlayerObject_updateRotation_c36a74cf_fn = void (*)(PlayerObject*, float, float);
inline constexpr std::uintptr_t PlayerObject_updateRotation_c36a74cf_elf_va = 0x00625a28u;

using PlayerObject_updateShipRotation_90b3b9ec_fn = void (*)(PlayerObject*, float);
inline constexpr std::uintptr_t PlayerObject_updateShipRotation_90b3b9ec_elf_va = 0x00625660u;

using PlayerObject_updateSlopeRotation_53e474a7_fn = void (*)(PlayerObject*, float);
inline constexpr std::uintptr_t PlayerObject_updateSlopeRotation_53e474a7_elf_va = 0x00625b90u;

using PlayerObject_updateSpecial_2d0f489b_fn = void (*)(PlayerObject*, float);
inline constexpr std::uintptr_t PlayerObject_updateSpecial_2d0f489b_elf_va = 0x00622b40u;

using PlayerObject_updateStateVariables_1c73f6c2_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_updateStateVariables_1c73f6c2_elf_va = 0x00632174u;

using PlayerObject_updateStaticForce_d3018727_fn = void (*)(PlayerObject*, float, float, bool);
inline constexpr std::uintptr_t PlayerObject_updateStaticForce_d3018727_elf_va = 0x006290a0u;

using PlayerObject_updateStreakBlend_4cabc343_fn = void (*)(PlayerObject*, bool);
inline constexpr std::uintptr_t PlayerObject_updateStreakBlend_4cabc343_elf_va = 0x00622a04u;

using PlayerObject_updateSwingFire_608bb44a_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_updateSwingFire_608bb44a_elf_va = 0x0062e768u;

using PlayerObject_updateTimeMod_8e0a2057_fn = void (*)(PlayerObject*, float, bool);
inline constexpr std::uintptr_t PlayerObject_updateTimeMod_8e0a2057_elf_va = 0x0062e048u;

using PlayerObject_usingWallLimitedMode_048b126b_fn = bool (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_usingWallLimitedMode_048b126b_elf_va = 0x0062adc4u;

using PlayerObject_yStartDown_e0b6396e_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_yStartDown_e0b6396e_elf_va = 0x0062e5f0u;

using PlayerObject_yStartUp_ac41ad93_fn = void (*)(PlayerObject*);
inline constexpr std::uintptr_t PlayerObject_yStartUp_ac41ad93_elf_va = 0x0062e5d0u;

using PlayLayer_onEnterTransitionDidFinish_41a91d45_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_onEnterTransitionDidFinish_41a91d45_elf_va = 0x005c92ccu;

using PlayLayer_onExit_eca52445_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_onExit_eca52445_elf_va = 0x005c94b4u;

using PlayLayer_postUpdate_89fd4bf7_fn = void (*)(PlayLayer*, float);
inline constexpr std::uintptr_t PlayLayer_postUpdate_89fd4bf7_elf_va = 0x005dc1b0u;

using PlayLayer_checkForEnd_e6df2509_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_checkForEnd_e6df2509_elf_va = 0x005c9198u;

using PlayLayer_updateVerifyDamage_a6e44bdf_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_updateVerifyDamage_a6e44bdf_elf_va = 0x005c867cu;

using PlayLayer_updateAttemptTime_1e41a74d_fn = void (*)(PlayLayer*, float);
inline constexpr std::uintptr_t PlayLayer_updateAttemptTime_1e41a74d_elf_va = 0x005cd1c4u;

using PlayLayer_updateVisibility_2003091b_fn = void (*)(PlayLayer*, float);
inline constexpr std::uintptr_t PlayLayer_updateVisibility_2003091b_elf_va = 0x005ce0a0u;

using PlayLayer_opacityForObject_ce6d3dd3_fn = float (*)(PlayLayer*, GameObject*);
inline constexpr std::uintptr_t PlayLayer_opacityForObject_ce6d3dd3_elf_va = 0x005c8f7cu;

using PlayLayer_toggleGlitter_7265463b_fn = void (*)(PlayLayer*, bool);
inline constexpr std::uintptr_t PlayLayer_toggleGlitter_7265463b_elf_va = 0x005c9500u;

using PlayLayer_destroyPlayer_36d56cbe_fn = void (*)(PlayLayer*, PlayerObject*, GameObject*);
inline constexpr std::uintptr_t PlayLayer_destroyPlayer_36d56cbe_elf_va = 0x005d1ae8u;

using PlayLayer_toggleGroundVisibility_0d83d5dc_fn = void (*)(PlayLayer*, bool);
inline constexpr std::uintptr_t PlayLayer_toggleGroundVisibility_0d83d5dc_elf_va = 0x005c9150u;

using PlayLayer_toggleMGVisibility_2e2f54ef_fn = void (*)(PlayLayer*, bool);
inline constexpr std::uintptr_t PlayLayer_toggleMGVisibility_2e2f54ef_elf_va = 0x005c9184u;

using PlayLayer_toggleHideAttempts_6d43948e_fn = void (*)(PlayLayer*, bool);
inline constexpr std::uintptr_t PlayLayer_toggleHideAttempts_6d43948e_elf_va = 0x005c93fcu;

using PlayLayer_resetSPTriggered_b75c56ac_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_resetSPTriggered_b75c56ac_elf_va = 0x005c8620u;

using PlayLayer_updateTimeWarp_c431d29f_fn = void (*)(PlayLayer*, float);
inline constexpr std::uintptr_t PlayLayer_updateTimeWarp_c431d29f_elf_va = 0x005c8b90u;

using PlayLayer_playGravityEffect_a852ce83_fn = void (*)(PlayLayer*, bool);
inline constexpr std::uintptr_t PlayLayer_playGravityEffect_a852ce83_elf_va = 0x005d2f54u;

using PlayLayer_manualUpdateObjectColors_4a6752ae_fn = void (*)(PlayLayer*, GameObject*);
inline constexpr std::uintptr_t PlayLayer_manualUpdateObjectColors_4a6752ae_elf_va = 0x005c8f84u;

using PlayLayer_checkpointActivated_ac51e3fd_fn = void (*)(PlayLayer*, CheckpointGameObject*);
inline constexpr std::uintptr_t PlayLayer_checkpointActivated_ac51e3fd_elf_va = 0x005c92b8u;

using PlayLayer_flipArt_5640c1e3_fn = void (*)(PlayLayer*, bool);
inline constexpr std::uintptr_t PlayLayer_flipArt_5640c1e3_elf_va = 0x005c85e4u;

using PlayLayer_updateTimeLabel_139b867d_fn = void (*)(PlayLayer*, int, int, bool);
inline constexpr std::uintptr_t PlayLayer_updateTimeLabel_139b867d_elf_va = 0x005c9aa4u;

using PlayLayer_toggleProgressbar_30a9fdb3_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_toggleProgressbar_30a9fdb3_elf_va = 0x005cf220u;

using PlayLayer_toggleInfoLabel_f1cbdef0_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_toggleInfoLabel_f1cbdef0_elf_va = 0x005dc168u;

using PlayLayer_removeAllCheckpoints_807e751c_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_removeAllCheckpoints_807e751c_elf_va = 0x005d2e30u;

using PlayLayer_toggleMusicInPractice_39ffcb39_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_toggleMusicInPractice_39ffcb39_elf_va = 0x005c8ff0u;

using PlayLayer_processCheckpoints_7a3a14e3_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_processCheckpoints_7a3a14e3_elf_va = 0x005e42dcu;

using PlayLayer_resetLevel_3a67145a_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_resetLevel_3a67145a_elf_va = 0x005e5158u;

using PlayLayer_addObject_ed8ff39b_fn = void (*)(PlayLayer*, GameObject*);
inline constexpr std::uintptr_t PlayLayer_addObject_ed8ff39b_elf_va = 0x005cc428u;

using PlayLayer_addToGroupOld_ec3c78d1_fn = void (*)(PlayLayer*, GameObject*);
inline constexpr std::uintptr_t PlayLayer_addToGroupOld_ec3c78d1_elf_va = 0x005ccff4u;

using PlayLayer_applyCustomEnterEffect_e5a025de_fn = void (*)(PlayLayer*, GameObject*, bool);
inline constexpr std::uintptr_t PlayLayer_applyCustomEnterEffect_e5a025de_elf_va = 0x005cd210u;

using PlayLayer_applyEnterEffect_f1796aa8_fn = void (*)(PlayLayer*, GameObject*, int, bool);
inline constexpr std::uintptr_t PlayLayer_applyEnterEffect_f1796aa8_elf_va = 0x005cdad8u;

using PlayLayer_canPauseGame_d1e89343_fn = bool (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_canPauseGame_d1e89343_elf_va = 0x005d2628u;

using PlayLayer_commitJumps_e3fbaece_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_commitJumps_e3fbaece_elf_va = 0x005d0b28u;

using PlayLayer_createObjectsFromSetupFinished_ab15b40c_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_createObjectsFromSetupFinished_ab15b40c_elf_va = 0x005d7cb0u;

using PlayLayer_delayedFullReset_c6d50901_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_delayedFullReset_c6d50901_elf_va = 0x005d0624u;

using PlayLayer_delayedResetLevel_eee01f4b_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_delayedResetLevel_eee01f4b_elf_va = 0x005c9368u;

using PlayLayer_fullReset_d41ffc7c_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_fullReset_d41ffc7c_elf_va = 0x005d2528u;

using PlayLayer_getCurrentPercent_7017fad8_fn = float (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_getCurrentPercent_7017fad8_elf_va = 0x005cef48u;

using PlayLayer_getCurrentPercentInt_92c2b7b4_fn = int (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_getCurrentPercentInt_92c2b7b4_elf_va = 0x005cf3b8u;

using PlayLayer_gravityEffectFinished_36c0010b_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_gravityEffectFinished_36c0010b_elf_va = 0x005c85d0u;

using PlayLayer_incrementJumps_f103edf2_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_incrementJumps_f103edf2_elf_va = 0x005d0aa4u;

using PlayLayer_isGameplayActive_fe3d0c4d_fn = bool (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_isGameplayActive_fe3d0c4d_elf_va = 0x005d2b98u;

using PlayLayer_levelComplete_af754760_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_levelComplete_af754760_elf_va = 0x005d0b5cu;

using PlayLayer_loadDefaultColors_d3ae92c0_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_loadDefaultColors_d3ae92c0_elf_va = 0x005da708u;

using PlayLayer_onQuit_7dd0b961_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_onQuit_7dd0b961_elf_va = 0x005d0838u;

using PlayLayer_optimizeColorGroups_50385be0_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_optimizeColorGroups_50385be0_elf_va = 0x005d81ccu;

using PlayLayer_optimizeOpacityGroups_f458efdf_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_optimizeOpacityGroups_f458efdf_elf_va = 0x005d836cu;

using PlayLayer_pauseGame_393aee44_fn = void (*)(PlayLayer*, bool);
inline constexpr std::uintptr_t PlayLayer_pauseGame_393aee44_elf_va = 0x005d2644u;

using PlayLayer_prepareMusic_372d004e_fn = void (*)(PlayLayer*, bool);
inline constexpr std::uintptr_t PlayLayer_prepareMusic_372d004e_elf_va = 0x005d29f8u;

using PlayLayer_processCreateObjectsFromSetup_b4ebe99a_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_processCreateObjectsFromSetup_b4ebe99a_elf_va = 0x005dd06cu;

using PlayLayer_processLoadedMoveActions_872146eb_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_processLoadedMoveActions_872146eb_elf_va = 0x005d3d28u;

using PlayLayer_queueCheckpoint_17cbe1b4_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_queueCheckpoint_17cbe1b4_elf_va = 0x005cf668u;

using PlayLayer_removeAllObjects_b0188070_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_removeAllObjects_b0188070_elf_va = 0x005d2bc4u;

using PlayLayer_removeCheckpoint_a0ed96e3_fn = void (*)(PlayLayer*, bool);
inline constexpr std::uintptr_t PlayLayer_removeCheckpoint_a0ed96e3_elf_va = 0x005d2d38u;

using PlayLayer_removeFromGroupOld_63baa748_fn = void (*)(PlayLayer*, GameObject*);
inline constexpr std::uintptr_t PlayLayer_removeFromGroupOld_63baa748_elf_va = 0x005cd100u;

using PlayLayer_resetLevelFromStart_04cec424_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_resetLevelFromStart_04cec424_elf_va = 0x005d0690u;

using PlayLayer_resume_a914744b_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_resume_a914744b_elf_va = 0x005d28acu;

using PlayLayer_resumeAndRestart_a58db7ae_fn = void (*)(PlayLayer*, bool);
inline constexpr std::uintptr_t PlayLayer_resumeAndRestart_a58db7ae_elf_va = 0x005d275cu;

using PlayLayer_scanActiveSaveObjects_279928a0_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_scanActiveSaveObjects_279928a0_elf_va = 0x005cfd88u;

using PlayLayer_scanDynamicSaveObjects_8611e5b3_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_scanDynamicSaveObjects_8611e5b3_elf_va = 0x005d850cu;

using PlayLayer_setupHasCompleted_4cf38b4c_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_setupHasCompleted_4cf38b4c_elf_va = 0x005dc284u;

using PlayLayer_shouldBlend_b7796790_fn = bool (*)(PlayLayer*, int);
inline constexpr std::uintptr_t PlayLayer_shouldBlend_b7796790_elf_va = 0x005cc420u;

using PlayLayer_shouldDebugDraw_b8c7217b_fn = bool (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_shouldDebugDraw_b8c7217b_elf_va = 0x005c9da0u;

using PlayLayer_showCompleteEffect_bb71bed0_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_showCompleteEffect_bb71bed0_elf_va = 0x005ca684u;

using PlayLayer_showCompleteText_8d9e4cfb_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_showCompleteText_8d9e4cfb_elf_va = 0x005ca03cu;

using PlayLayer_showEndLayer_c6e2156c_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_showEndLayer_c6e2156c_elf_va = 0x005c8e1cu;

using PlayLayer_showHint_8ff74261_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_showHint_8ff74261_elf_va = 0x005cf3d0u;

using PlayLayer_showNewBest_d8bcfed4_fn = void (*)(PlayLayer*, bool, int, int, bool, bool, bool);
inline constexpr std::uintptr_t PlayLayer_showNewBest_d8bcfed4_elf_va = 0x005caac4u;

using PlayLayer_showRetryLayer_b3913fc7_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_showRetryLayer_b3913fc7_elf_va = 0x005c8e9cu;

using PlayLayer_showTwoPlayerGuide_65195768_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_showTwoPlayerGuide_65195768_elf_va = 0x005c8768u;

using PlayLayer_spawnCircle_1a52cb74_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_spawnCircle_1a52cb74_elf_va = 0x005ca5acu;

using PlayLayer_spawnFirework_60a14964_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_spawnFirework_60a14964_elf_va = 0x005c8ba4u;

using PlayLayer_startGame_19a57608_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_startGame_19a57608_elf_va = 0x005e45e8u;

using PlayLayer_startGameDelayed_83bad609_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_startGameDelayed_83bad609_elf_va = 0x005e464cu;

using PlayLayer_startMusic_509f2b8a_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_startMusic_509f2b8a_elf_va = 0x005e4508u;

using PlayLayer_startRecording_8c68fdf9_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_startRecording_8c68fdf9_elf_va = 0x005c866cu;

using PlayLayer_startRecordingDelayed_fdbfa6c0_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_startRecordingDelayed_fdbfa6c0_elf_va = 0x005d07c0u;

using PlayLayer_stopRecording_3d543a8e_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_stopRecording_3d543a8e_elf_va = 0x005d0830u;

using PlayLayer_toggleBGEffectVisibility_66e162b3_fn = void (*)(PlayLayer*, bool);
inline constexpr std::uintptr_t PlayLayer_toggleBGEffectVisibility_66e162b3_elf_va = 0x005d0768u;

using PlayLayer_toggleDebugDraw_24540df8_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_toggleDebugDraw_24540df8_elf_va = 0x005c9dc4u;

using PlayLayer_toggleGhostEffect_1f74c6c8_fn = void (*)(PlayLayer*, int);
inline constexpr std::uintptr_t PlayLayer_toggleGhostEffect_1f74c6c8_elf_va = 0x005d0724u;

using PlayLayer_toggleIgnoreDamage_f1c08bb5_fn = void (*)(PlayLayer*, bool);
inline constexpr std::uintptr_t PlayLayer_toggleIgnoreDamage_f1c08bb5_elf_va = 0x005c9f98u;

using PlayLayer_togglePracticeMode_154b728f_fn = void (*)(PlayLayer*, bool);
inline constexpr std::uintptr_t PlayLayer_togglePracticeMode_154b728f_elf_va = 0x005d23bcu;

using PlayLayer_tryStartRecord_9ce945ba_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_tryStartRecord_9ce945ba_elf_va = 0x005d0798u;

using PlayLayer_updateAttempts_0f7d039f_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_updateAttempts_0f7d039f_elf_va = 0x005d08c0u;

using PlayLayer_updateDebugDrawSettings_48d22eed_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_updateDebugDrawSettings_48d22eed_elf_va = 0x005c9e50u;

using PlayLayer_updateEffectPositions_524a9704_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_updateEffectPositions_524a9704_elf_va = 0x005cf580u;

using PlayLayer_updateInfoLabel_a3d485a3_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_updateInfoLabel_a3d485a3_elf_va = 0x005da978u;

using PlayLayer_updateProgressbar_137778f4_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_updateProgressbar_137778f4_elf_va = 0x005cefd8u;

using PlayLayer_updateScreenRotation_e6fae9fd_fn = void (*)(PlayLayer*, int, bool, bool, float, int, float, int, int);
inline constexpr std::uintptr_t PlayLayer_updateScreenRotation_e6fae9fd_elf_va = 0x005cbfc4u;

using PlayLayer_updateTestModeLabel_8ad53f6f_fn = void (*)(PlayLayer*);
inline constexpr std::uintptr_t PlayLayer_updateTestModeLabel_8ad53f6f_elf_va = 0x005c9eb0u;

} // namespace falkana::recovered::android64
