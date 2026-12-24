/*
 * Falkana-GD original gameplay reconstruction evidence
 * Source binary: libcocos2dcpp.so, GD Android 2.2081, AArch64.
 * This file preserves selected Ghidra decompiler output verbatim for analysis.
 * It is NOT a standalone compilable implementation: inferred ABI types, class
 * layouts, globals, Cocos runtime calls, and unresolved/failed functions remain.
 * Do not link this file into the Axmol runtime as-is.
 */
/* SOURCE: Dropbox extraction part-00026.c */
/* ===== 006cc428 addObject ===== */
/* ABI signature: undefined __thiscall addObject(PlayLayer * this, GameObject * param_1) */

/* PlayLayer::addObject(GameObject*) */

void __thiscall PlayLayer::addObject(PlayLayer *this,GameObject *param_1)

{
  int iVar1;
  GameObject GVar2;
  GameObject GVar3;
  char cVar4;
  byte bVar5;
  int iVar6;
  uint uVar7;
  undefined4 uVar8;
  float *pfVar9;
  char *pcVar10;
  GameObject *pGVar11;
  CCPoint *pCVar12;
  long lVar13;
  long *plVar14;
  code *pcVar15;
  code *pcVar16;
  float fVar17;
  float fVar18;
  float local_18;
  float local_14;
  float local_10 [2];
  long local_8;
  
  local_8 = *(long *)PTR___stack_chk_guard_0132a970;
  if (param_1 == (GameObject *)0x0) goto LAB_006cc694;
  iVar6 = (**(code **)(*(long *)param_1 + 0x6f8))(param_1);
  if (iVar6 == 0x19) {
    GameObject::determineSlopeDirection(param_1);
  }
  else {
    GameObject::updateIsOriented(param_1);
  }
  (**(code **)(*(long *)param_1 + 0x148))(param_1,0);
  (**(code **)(*(long *)param_1 + 0x708))((CCPoint *)local_10,param_1);
  if (*(float *)(this + 0x38b0) < local_10[0]) {
    (**(code **)(*(long *)param_1 + 0x708))((CCPoint *)local_10,param_1);
    *(float *)(this + 0x38b0) = local_10[0];
  }
  cVar4 = GameObject::isSettingsObject(param_1);
  if ((cVar4 == '\0') &&
     ((iVar6 = (**(code **)(*(long *)param_1 + 0x6f8))(param_1), iVar6 != 0x14 ||
      (((*(int *)(param_1 + 0x4d0) == 1 && (param_1[0x5b0] != (GameObject)0x0)) ||
       (*(int *)(param_1 + 0x3f4) == 0x80f)))))) {
    (**(code **)(*(long *)this + 0x510))(this,param_1);
  }
  else {
    *(undefined4 *)(param_1 + 0x274) = 0xffffffff;
  }
  cocos2d::CCArray::addObject(*(CCArray **)(this + 0xe10),(CCObject *)param_1);
  GJBaseGameLayer::addToGroups((GJBaseGameLayer *)this,param_1,true);
  if (*(int *)(param_1 + 0x3f4) == 0x64f) {
    GJBaseGameLayer::addObjectCounter((GJBaseGameLayer *)this,(LabelGameObject *)param_1);
LAB_006cc52c:
    GameObject::getActiveColorForMode(param_1,*(int *)(param_1 + 0x290),true);
    cVar4 = GameObject::hasSecondaryColor(param_1);
  }
  else {
    iVar6 = (**(code **)(*(long *)param_1 + 0x6f8))(param_1);
    if ((iVar6 != 0x1e) && (iVar6 = (**(code **)(*(long *)param_1 + 0x6f8))(param_1), iVar6 != 0x1f)
       ) goto LAB_006cc52c;
    cocos2d::CCArray::addObject(*(CCArray **)(this + 0x38a0),(CCObject *)param_1);
    GameObject::getActiveColorForMode(param_1,*(int *)(param_1 + 0x290),true);
    cVar4 = GameObject::hasSecondaryColor(param_1);
  }
  if (cVar4 != '\0') {
    GameObject::getActiveColorForMode(param_1,*(int *)(param_1 + 0x294),false);
  }
  if ((param_1[0x4d4] != (GameObject)0x0) && (*(int *)(param_1 + 0x4d0) == 1)) {
    if ((param_1[0x5b0] == (GameObject)0x0) && (param_1[0x5b1] == (GameObject)0x0)) {
      cocos2d::CCArray::addObject(*(CCArray **)(this + 0xe20),(CCObject *)param_1);
    }
    else {
      cVar4 = (**(code **)(*(long *)param_1 + 0x688))(param_1);
      if (cVar4 != '\0') {
        cocos2d::CCArray::addObject(*(CCArray **)(this + 0xe20),(CCObject *)param_1);
      }
    }
  }
  if (this[0x310e] != (PlayLayer)0x0) {
    param_1[0x2c4] = (GameObject)0x0;
  }
  iVar6 = *(int *)(param_1 + 0x3f4);
  if (iVar6 == 0x2eb) {
    pCVar12 = (CCPoint *)(**(code **)(*(long *)param_1 + 0xc0))(param_1);
    cocos2d::CCPoint::CCPoint((CCPoint *)&local_18,pCVar12);
    lVar13 = (**(code **)(*(long *)param_1 + 0xc0))(param_1);
    local_14 = *(float *)(lVar13 + 4) + *(float *)(param_1 + 0x72c);
    fVar18 = (float)TeleportPortalObject::getTeleportXOff
                              ((TeleportPortalObject *)param_1,*(CCNode **)(this + 0xb28));
    local_18 = fVar18 + local_18;
    pGVar11 = (GameObject *)TeleportPortalObject::create("portal_16_front_001.png",false);
    *(GameObject **)(param_1 + 0x720) = pGVar11;
    *(undefined4 *)(pGVar11 + 0x3f4) = 0x2ed;
    (**(code **)(*(long *)pGVar11 + 0x4e0))();
    pcVar16 = *(code **)(*(long *)pGVar11 + 0x548);
    cocos2d::CCPoint::CCPoint((CCPoint *)local_10,(CCPoint *)&local_18);
    (*pcVar16)(pGVar11,(CCPoint *)local_10);
    lVar13 = *(long *)param_1;
    *(undefined4 *)(pGVar11 + 0x458) = *(undefined4 *)(param_1 + 0x458);
    pcVar16 = *(code **)(lVar13 + 0x580);
    *(undefined4 *)(pGVar11 + 0x408) = *(undefined4 *)(param_1 + 0x408);
    pGVar11[0x40c] = (GameObject)0x1;
    pcVar15 = *(code **)(*(long *)pGVar11 + 0x4c8);
    bVar5 = (*pcVar16)(param_1);
    (*pcVar15)(pGVar11,bVar5 ^ 1);
    bVar5 = (**(code **)(*(long *)param_1 + 0x580))(param_1);
    pGVar11[0x3d4] = (GameObject)(bVar5 ^ 1);
    lVar13 = *(long *)param_1;
    pGVar11[0x402] = param_1[0x402];
    pcVar16 = *(code **)(lVar13 + 0x160);
    pGVar11[0x403] = param_1[0x403];
    pGVar11[0x404] = param_1[0x404];
    uVar8 = (*pcVar16)(param_1);
    (**(code **)(*(long *)pGVar11 + 0x158))(pGVar11);
    *(undefined4 *)(pGVar11 + 0x3bc) = uVar8;
    *(undefined4 *)(pGVar11 + 0x3c0) = uVar8;
    GameObject::copyGroups(pGVar11,param_1);
    GameObject::updateCustomScaleX(pGVar11,*(float *)(param_1 + 0x470));
    GameObject::updateCustomScaleY(pGVar11,*(float *)(param_1 + 0x474));
    uVar8 = *(undefined4 *)(param_1 + 0x51c);
    GVar2 = param_1[0x4fe];
    *(undefined4 *)(pGVar11 + 0x518) = *(undefined4 *)(param_1 + 0x518);
    *(undefined4 *)(pGVar11 + 0x51c) = uVar8;
    if (GVar2 != (GameObject)0x0) {
      pGVar11[0x4fe] = (GameObject)0x1;
    }
    (**(code **)(*(long *)pGVar11 + 0x640))(pGVar11);
    addObject(this,pGVar11);
    iVar6 = *(int *)(param_1 + 0x3f4);
  }
  if (iVar6 < 0x120) {
    if (0x11d < iVar6) goto LAB_006cc878;
    if (iVar6 == 0x24) goto LAB_006cc7fc;
    if (iVar6 < 0x25) {
      if (iVar6 < 0x12) {
        if (iVar6 < 0xf) {
          if (iVar6 - 10U < 4) goto LAB_006cc878;
        }
        else {
          pcVar10 = (char *)GameObject::getBallFrame(*(int *)(this + 0x38ac));
          pGVar11 = (GameObject *)GameObject::createWithFrame(pcVar10);
          *(undefined4 *)(pGVar11 + 0x3f4) = 0x25;
          (**(code **)(*(long *)pGVar11 + 0x4e0))();
          if (*(int *)(param_1 + 0x290) != 0x3ec) {
            GameObject::setMainColorMode(pGVar11,*(int *)(param_1 + 0x290));
          }
          GameObject::setDefaultMainColorMode(param_1,0);
          (**(code **)(*(long *)param_1 + 0x640))(param_1);
          (**(code **)(*(long *)pGVar11 + 0x640))(pGVar11);
          *(undefined4 *)(param_1 + 0x518) = 0;
          fVar18 = *(float *)(param_1 + 0x1b0);
          *(undefined4 *)(param_1 + 0x51c) = 0;
          fVar17 = *(float *)(param_1 + 0x1b4);
          *(undefined4 *)(pGVar11 + 0x518) = 0;
          *(undefined4 *)(pGVar11 + 0x51c) = 0;
          cocos2d::CCPoint::CCPoint((CCPoint *)local_10,fVar18 * 0.5,fVar17 + 10.0);
          cocos2d::CCNode::convertToWorldSpace((CCPoint *)param_1);
          pcVar16 = *(code **)(*(long *)pGVar11 + 0x548);
          cocos2d::CCNode::convertToNodeSpace(*(CCPoint **)(this + 0xb30));
          (*pcVar16)(pGVar11,(CCPoint *)local_10);
          (**(code **)(*(long *)pGVar11 + 0xa0))(_FUN_006ccff0,pGVar11);
          (**(code **)(*(long *)this + 0x510))(this,pGVar11);
          cocos2d::CCArray::addObject(*(CCArray **)(this + 0xe10),(CCObject *)pGVar11);
          (**(code **)(*(long *)pGVar11 + 0x148))(pGVar11,0);
          GameObject::copyGroups(pGVar11,param_1);
          GJBaseGameLayer::addToGroups((GJBaseGameLayer *)this,pGVar11,true);
        }
      }
      else if (0x1c < iVar6) {
        if (iVar6 < 0x1f) goto LAB_006ccae0;
        if ((iVar6 == 0x1f) && (*(char *)(*(long *)(param_1 + 0x720) + 0x173) == '\0')) {
          plVar14 = *(long **)(this + 0x31e8);
          if (plVar14 == (long *)0x0) {
            fVar18 = 0.0;
            iVar6 = -1;
          }
          else {
            iVar6 = *(int *)(plVar14[0xe4] + 0x174);
            pfVar9 = (float *)(**(code **)(*plVar14 + 0xc0))(plVar14);
            fVar18 = *pfVar9;
          }
          pfVar9 = (float *)(**(code **)(*(long *)param_1 + 0xc0))(param_1);
          iVar1 = *(int *)(*(long *)(param_1 + 0x720) + 0x174);
          bVar5 = *(byte *)(*(long *)(param_1 + 0x720) + 0x172);
          if (((iVar6 < iVar1) || ((fVar18 < *pfVar9 && (bVar5 < (iVar6 <= iVar1))))) ||
             ((*pfVar9 < fVar18 && ((bVar5 != 0 && (iVar6 <= iVar1)))))) {
            GJBaseGameLayer::setStartPosObject((GJBaseGameLayer *)this,(StartPosObject *)param_1);
            this[0x3290] = (PlayLayer)0x1;
          }
        }
      }
    }
    else {
      if (iVar6 == 99) goto LAB_006cc878;
      if (iVar6 < 100) {
        if (0x2c < iVar6) {
          if (iVar6 < 0x30) goto LAB_006cc878;
          if (iVar6 == 0x54) goto LAB_006cc7fc;
        }
      }
      else {
        if (iVar6 == 0x69) goto LAB_006ccae0;
        if (iVar6 < 0x6a) {
          if (iVar6 == 0x65) goto LAB_006cc878;
        }
        else {
          if (iVar6 == 0x6f) goto LAB_006cc878;
          if (iVar6 == 0x8d) goto LAB_006cc7fc;
        }
      }
    }
    goto LAB_006cc668;
  }
  if (iVar6 == 0x3fe) {
LAB_006cc7fc:
    GJBaseGameLayer::addGuideArt((GJBaseGameLayer *)this,param_1);
    cVar4 = GameObject::isSpeedObject(param_1);
    if (cVar4 != '\0') goto LAB_006cc678;
LAB_006cc818:
    if (((*(int *)(param_1 + 0x4d0) != 1) || (param_1[0x6e4] == (GameObject)0x0)) ||
       (param_1[0x6d8] == (GameObject)0x0)) goto LAB_006cc694;
  }
  else {
    if (iVar6 < 0x3ff) {
      if (iVar6 != 0x2eb) {
        if (0x2eb < iVar6) {
          if (iVar6 < 0x385) {
            if (iVar6 < 899) {
              if (iVar6 == 0x2ed) goto LAB_006cc878;
            }
            else {
LAB_006ccae0:
              if (param_1[0x5bd] == (GameObject)0x0) {
                if (param_1[0x5be] != (GameObject)0x0) {
                  lVar13 = *(long *)(this + 0xdf8);
                  GVar2 = *(GameObject *)(lVar13 + 0xa5d);
                  GVar3 = *(GameObject *)(lVar13 + 0xa5e);
                  param_1[0x59a] = *(GameObject *)(lVar13 + 0xa5f);
                  param_1[0x598] = GVar2;
                  param_1[0x599] = GVar3;
                }
              }
              else {
                lVar13 = *(long *)(this + 0xdf8);
                GVar2 = *(GameObject *)(lVar13 + 0xa5a);
                GVar3 = *(GameObject *)(lVar13 + 0xa5b);
                param_1[0x59a] = *(GameObject *)(lVar13 + 0xa5c);
                param_1[0x598] = GVar2;
                param_1[0x599] = GVar3;
              }
            }
          }
          else if (iVar6 == 0x393) goto LAB_006ccae0;
          goto LAB_006cc668;
        }
        if (iVar6 == 0x2e8) goto LAB_006ccae0;
        if ((iVar6 != 0x2e9) && (iVar6 != 0x294)) goto LAB_006cc668;
      }
      goto LAB_006cc878;
    }
    if (iVar6 == 0x718) {
      if (param_1[0x67d] != (GameObject)0x0) {
        cocos2d::CCArray::addObject(*(CCArray **)(this + 0xe18),(CCObject *)param_1);
      }
    }
    else if (iVar6 < 0x719) {
      if (iVar6 == 0x533) {
LAB_006cc878:
        if (param_1[0x4fe] == (GameObject)0x0) {
          uVar7 = GJBaseGameLayer::addGuideArt((GJBaseGameLayer *)this,param_1);
          iVar6 = *(int *)(param_1 + 0x3f4);
          if (iVar6 == 0x11e) {
            pcVar10 = "portal_11_back_001.png";
          }
          else if (iVar6 < 0x11f) {
            if (iVar6 == 0x2e) {
              pcVar10 = "portal_06_back_001.png";
            }
            else if (iVar6 < 0x2f) {
              if (iVar6 == 0xc) {
                pcVar10 = "portal_03_back_001.png";
              }
              else if (iVar6 < 0xd) {
                pcVar10 = "portal_02_back_001.png";
                if (iVar6 != 0xb) goto LAB_006cceb4;
              }
              else if (iVar6 == 0xd) {
                pcVar10 = "portal_04_back_001.png";
              }
              else {
                pcVar10 = "portal_05_back_001.png";
                if (iVar6 != 0x2d) goto LAB_006cceb4;
              }
            }
            else if (iVar6 == 99) {
              pcVar10 = "portal_08_back_001.png";
            }
            else if (iVar6 < 100) {
              pcVar10 = "portal_07_back_001.png";
              if (iVar6 != 0x2f) goto LAB_006cceb4;
            }
            else if (iVar6 == 0x65) {
              pcVar10 = "portal_09_back_001.png";
            }
            else {
              pcVar10 = "portal_10_back_001.png";
              if (iVar6 != 0x6f) goto LAB_006cceb4;
            }
          }
          else if (iVar6 == 0x2ed) {
LAB_006ccfb0:
            pcVar10 = "portal_16_back_001.png";
          }
          else if (iVar6 < 0x2ee) {
            if (iVar6 == 0x294) {
              pcVar10 = "portal_13_back_001.png";
            }
            else if (iVar6 < 0x295) {
              pcVar10 = "portal_12_back_001.png";
              if (iVar6 != 0x11f) goto LAB_006cceb4;
            }
            else if (iVar6 == 0x2e9) {
              pcVar10 = "portal_14_back_001.png";
            }
            else {
              if (iVar6 == 0x2eb) goto LAB_006ccf8c;
LAB_006cceb4:
              pcVar10 = "portal_01_back_001.png";
            }
          }
          else {
            if (iVar6 == 0x810) goto LAB_006ccfb0;
            if (iVar6 < 0x811) {
              if (iVar6 == 0x533) {
                pcVar10 = "portal_17_back_001.png";
              }
              else {
                pcVar10 = "portal_18_back_001.png";
                if (iVar6 != 0x78d) goto LAB_006cceb4;
              }
            }
            else if (iVar6 == 0xb56) {
LAB_006ccf8c:
              pcVar10 = "portal_15_back_001.png";
            }
            else {
              pcVar10 = "portal_19_back_001.png";
              if (iVar6 != 0xb6e) goto LAB_006cceb4;
            }
          }
          pGVar11 = (GameObject *)GameObject::createWithFrame(pcVar10);
          *(undefined4 *)(pGVar11 + 0x3f4) = 0x26;
          (**(code **)(*(long *)pGVar11 + 0x700))(pGVar11,7);
          pGVar11[0x4fa] = (GameObject)0x1;
          (**(code **)(*(long *)pGVar11 + 0x4e0))(pGVar11);
          pcVar16 = *(code **)(*(long *)pGVar11 + 0x548);
          pCVar12 = (CCPoint *)(**(code **)(*(long *)param_1 + 0xc0))(param_1);
          cocos2d::CCPoint::CCPoint((CCPoint *)local_10,pCVar12);
          (*pcVar16)(pGVar11,(CCPoint *)local_10);
          pGVar11[0x40c] = (GameObject)0x1;
          *(undefined4 *)(pGVar11 + 0x44c) = 4;
          iVar6 = GameObject::getObjectZOrder(param_1);
          pcVar16 = *(code **)(*(long *)param_1 + 0x580);
          *(uint *)(pGVar11 + 0x408) = iVar6 + -100 + (uVar7 & 0xff);
          pcVar15 = *(code **)(*(long *)pGVar11 + 0x4c8);
          uVar8 = (*pcVar16)(param_1);
          (*pcVar15)(pGVar11,uVar8);
          pcVar16 = *(code **)(*(long *)pGVar11 + 0x4d0);
          uVar8 = (**(code **)(*(long *)param_1 + 0x588))(param_1);
          (*pcVar16)(pGVar11,uVar8);
          pcVar16 = *(code **)(*(long *)pGVar11 + 0x168);
          (**(code **)(*(long *)param_1 + 0x170))(param_1);
          (*pcVar16)(pGVar11);
          pcVar16 = *(code **)(*(long *)pGVar11 + 0x178);
          (**(code **)(*(long *)param_1 + 0x180))(param_1);
          (*pcVar16)(pGVar11);
          GVar2 = param_1[0x3d4];
          *(undefined4 *)(pGVar11 + 0x3bc) = *(undefined4 *)(param_1 + 0x3bc);
          uVar8 = *(undefined4 *)(param_1 + 0x3c0);
          pGVar11[0x3d4] = GVar2;
          pGVar11[0x3d5] = param_1[0x3d5];
          *(undefined4 *)(pGVar11 + 0x3c0) = uVar8;
          GameObject::updateCustomScaleX(pGVar11,*(float *)(param_1 + 0x470));
          GameObject::updateCustomScaleY(pGVar11,*(float *)(param_1 + 0x474));
          GVar2 = param_1[0x402];
          pcVar16 = *(code **)(*(long *)this + 0x510);
          *(undefined4 *)(pGVar11 + 0x3c4) = *(undefined4 *)(param_1 + 0x3c4);
          uVar8 = *(undefined4 *)(param_1 + 0x3c8);
          pGVar11[0x402] = GVar2;
          pGVar11[0x403] = param_1[0x403];
          *(undefined4 *)(pGVar11 + 0x3c8) = uVar8;
          pGVar11[0x404] = param_1[0x404];
          (*pcVar16)(this,pGVar11);
          cocos2d::CCArray::addObject(*(CCArray **)(this + 0xe10),(CCObject *)pGVar11);
          GameObject::copyGroups(pGVar11,param_1);
          GJBaseGameLayer::addToGroups((GJBaseGameLayer *)this,pGVar11,true);
          lVar13 = *(long *)pGVar11;
          param_1[0x40c] = (GameObject)0x1;
          *(uint *)(param_1 + 0x408) = (uVar7 & 0xff) + 0xc;
          (**(code **)(lVar13 + 0x640))(pGVar11);
          uVar8 = *(undefined4 *)(param_1 + 0x518);
          *(undefined4 *)(pGVar11 + 0x51c) = *(undefined4 *)(param_1 + 0x51c);
          *(undefined4 *)(pGVar11 + 0x518) = uVar8;
        }
      }
      else if ((iVar6 == 0x535) || (iVar6 == 0x532)) goto LAB_006cc7fc;
    }
    else {
      if (iVar6 == 0x810) goto LAB_006cc878;
      if (iVar6 < 0x811) {
        if (iVar6 == 0x78d) goto LAB_006cc878;
      }
      else if ((iVar6 == 0xb56) || (iVar6 == 0xb6e)) goto LAB_006cc878;
    }
LAB_006cc668:
    cVar4 = GameObject::isSpeedObject(param_1);
    if (cVar4 == '\0') goto LAB_006cc818;
LAB_006cc678:
    if (param_1[0x6d8] == (GameObject)0x0) goto LAB_006cc818;
  }
  EffectGameObject::updateSpeedModType((EffectGameObject *)param_1);
  cocos2d::CCArray::addObject(*(CCArray **)(this + 0x3870),(CCObject *)param_1);
LAB_006cc694:
  if (local_8 != *(long *)PTR___stack_chk_guard_0132a970) {
                    /* WARNING: Subroutine does not return */
    __stack_chk_fail();
  }
  return;
}


/* END FUNCTION 006cc428 */

/* SOURCE: Dropbox extraction part-00026.c */
/* ===== 006d0b5c levelComplete ===== */
/* ABI signature: undefined __thiscall levelComplete(PlayLayer * this) */

/* PlayLayer::levelComplete() */

void __thiscall PlayLayer::levelComplete(PlayLayer *this)

{
  undefined4 uVar1;
  bool bVar2;
  float fVar3;
  char cVar4;
  PlayLayer PVar5;
  uint uVar6;
  int iVar7;
  undefined4 uVar8;
  int iVar9;
  long lVar10;
  CCArray *this_00;
  CCString *this_01;
  undefined8 uVar11;
  long *plVar12;
  CCFiniteTimeAction *pCVar13;
  CCAction *pCVar14;
  GameLevelManager *pGVar15;
  GameManager *this_02;
  GameStatsManager *pGVar16;
  int *piVar17;
  GJGameLevel *pGVar18;
  undefined1 uVar19;
  CCDictionary *this_03;
  undefined1 uVar20;
  char cVar21;
  code *pcVar22;
  uint uVar23;
  int iVar24;
  float fVar25;
  double dVar26;
  long local_28;
  long local_20;
  long local_18;
  long local_10;
  long local_8;
  
  lVar10 = *(long *)(this + 0x3a58);
  local_8 = *(long *)PTR___stack_chk_guard_0132a970;
  if (lVar10 == 0) {
    uVar20 = false;
    cVar21 = '\0';
    if (this[0x310e] != (PlayLayer)0x0) {
      uVar19 = false;
      goto LAB_006d0bac;
    }
  }
  else {
    uVar20 = *(undefined1 *)(lVar10 + 0x71c);
    uVar19 = *(undefined1 *)(lVar10 + 0x71e);
LAB_006d0bac:
    PlayerObject::playCompleteEffect(*(PlayerObject **)(this + 0xdf8),(bool)uVar20,(bool)uVar19);
    PlayerObject::playCompleteEffect(*(PlayerObject **)(this + 0xe00),(bool)uVar20,(bool)uVar19);
    cVar21 = uVar20;
  }
  if (*(double *)(this + 0x39a0) < *(double *)(this + 0x3998)) {
    *(double *)(this + 0x39a0) = *(double *)(this + 0x3998);
  }
  lVar10 = *(long *)(this + 0x8a0);
  if (((((*(int *)(lVar10 + 0x364) != 1) && (this[0x3250] == (PlayLayer)0x0)) &&
       (this[0x3290] == (PlayLayer)0x0)) &&
      (((this[0x3836] == (PlayLayer)0x0 && (0 < *(int *)(lVar10 + 0x2b0) - *(int *)(lVar10 + 0x2b4))
        ) && ((this[0x310e] == (PlayLayer)0x0 || (*(double *)(this + 0x3560) < 10.0)))))) &&
     (*(double *)(this + 0x39a0) < 10.0)) {
    this[0x379d] = (PlayLayer)0x1;
  }
  this[0x3570] = (PlayLayer)0x1;
  (**(code **)(*(long *)this + 0x588))(0x3f800000,this);
  PVar5 = this[0x3290];
  if (PVar5 == (PlayLayer)0x0) {
    if (this[0x3836] == (PlayLayer)0x0) {
      if (*(int *)(*(long *)(this + 0x8a0) + 0x364) == 2) {
        GJBaseGameLayer::getCapacityString();
        lVar10 = *(long *)(this + 0x8a0);
                    /* try { // try from 006d1010 to 006d1013 has its CatchHandler @ 006d1664 */
        FUN_00e18d28(&local_10,&local_18);
                    /* try { // try from 006d101c to 006d101f has its CatchHandler @ 006d15f0 */
        FUN_00e18ea8(lVar10 + 0x378,&local_10);
        if ((undefined *)(local_10 + -0x18) != PTR_DAT_0132efe8) {
          if (PTR_pthread_create_0132c8e8 == (undefined *)0x0) {
            iVar7 = *(int *)(local_10 + -8);
            *(int *)(local_10 + -8) = iVar7 + -1;
          }
          else {
            piVar17 = (int *)(local_10 + -8);
            do {
              iVar7 = *piVar17;
              cVar4 = '\x01';
              bVar2 = (bool)ExclusiveMonitorPass(piVar17,0x10);
              if (bVar2) {
                *piVar17 = iVar7 + -1;
                cVar4 = ExclusiveMonitorsStatus();
              }
            } while (cVar4 != '\0');
          }
          if (iVar7 < 1) {
            operator_delete((undefined *)(local_10 + -0x18));
          }
        }
        if (this[0x3250] == (PlayLayer)0x0) {
          iVar7 = *(int *)(this + 0x3d0);
          if (*(long *)(this + 0xe08) != 0) {
            *(int *)(*(long *)(this + 0xe08) + 0x1a0) = iVar7 / 2;
          }
          *(int *)(*(long *)(this + 0x8a0) + 0x390) = iVar7 / 2;
        }
        if ((undefined *)(local_18 + -0x18) != PTR_DAT_0132efe8) {
          if (PTR_pthread_create_0132c8e8 == (undefined *)0x0) {
            iVar7 = *(int *)(local_18 + -8);
            *(int *)(local_18 + -8) = iVar7 + -1;
          }
          else {
            piVar17 = (int *)(local_18 + -8);
            do {
              iVar7 = *piVar17;
              cVar4 = '\x01';
              bVar2 = (bool)ExclusiveMonitorPass(piVar17,0x10);
              if (bVar2) {
                *piVar17 = iVar7 + -1;
                cVar4 = ExclusiveMonitorsStatus();
              }
            } while (cVar4 != '\0');
          }
          if (iVar7 < 1) {
            operator_delete((undefined *)(local_18 + -0x18));
          }
        }
        if (this[0x379d] == (PlayLayer)0x0) {
          if (this[0x3290] == (PlayLayer)0x0) {
            if (this[0x3836] != (PlayLayer)0x0) {
              PVar5 = this[0x3290];
              goto LAB_006d0cf4;
            }
            goto LAB_006d0c3c;
          }
          goto LAB_006d0d00;
        }
      }
      else if (this[0x379d] == (PlayLayer)0x0) {
LAB_006d0c3c:
        if (this[0x3250] == (PlayLayer)0x0) {
          uVar23 = 0;
          this_00 = (CCArray *)cocos2d::CCDictionary::allKeys(*(CCDictionary **)(this + 0x3278));
          fVar25 = DAT_006d1704;
          fVar3 = DAT_006d1700;
          while (uVar6 = cocos2d::CCArray::count(this_00), uVar23 < uVar6) {
            this_01 = (CCString *)cocos2d::CCArray::objectAtIndex(this_00,uVar23);
            uVar11 = cocos2d::CCString::getCString(this_01);
            this_03 = *(CCDictionary **)(this + 0x3278);
            FUN_00e153b8((string *)&local_10,uVar11,&local_20);
                    /* try { // try from 006d0cac to 006d0caf has its CatchHandler @ 006d1660 */
            plVar12 = (long *)cocos2d::CCDictionary::objectForKey(this_03,(string *)&local_10);
            if ((undefined *)(local_10 + -0x18) != PTR_DAT_0132efe8) {
              if (PTR_pthread_create_0132c8e8 == (undefined *)0x0) {
                iVar7 = *(int *)(local_10 + -8);
                *(int *)(local_10 + -8) = iVar7 + -1;
              }
              else {
                piVar17 = (int *)(local_10 + -8);
                do {
                  iVar7 = *piVar17;
                  cVar4 = '\x01';
                  bVar2 = (bool)ExclusiveMonitorPass(piVar17,0x10);
                  if (bVar2) {
                    *piVar17 = iVar7 + -1;
                    cVar4 = ExclusiveMonitorsStatus();
                  }
                } while (cVar4 != '\0');
              }
              if (iVar7 < 1) {
                operator_delete((undefined *)(local_10 + -0x18));
              }
            }
            iVar7 = (**(code **)(*plVar12 + 0x6f8))(plVar12);
            if (iVar7 == 0x1f) {
              iVar7 = (int)plVar12[0xde];
              if (iVar7 == 2) {
                lVar10 = *(long *)(this + 0x8a0);
                uVar23 = uVar23 + 1;
                *(undefined4 *)(lVar10 + 0x300) = 1;
                iVar7 = rand();
                iVar7 = (int)((float)iVar7 * fVar3 * fVar25);
                *(int *)(lVar10 + 0x2fc) = iVar7;
                *(int *)(lVar10 + 0x2f8) = iVar7 + 1;
              }
              else if (iVar7 == 3) {
                lVar10 = *(long *)(this + 0x8a0);
                uVar23 = uVar23 + 1;
                *(undefined4 *)(lVar10 + 0x30c) = 1;
                iVar7 = rand();
                iVar7 = (int)((float)iVar7 * fVar3 * fVar25);
                *(int *)(lVar10 + 0x308) = iVar7;
                *(int *)(lVar10 + 0x304) = iVar7 + 1;
              }
              else {
                if (iVar7 != 1) goto LAB_006d0ce4;
                lVar10 = *(long *)(this + 0x8a0);
                uVar23 = uVar23 + 1;
                *(undefined4 *)(lVar10 + 0x2f4) = 1;
                iVar7 = rand();
                iVar7 = (int)((float)iVar7 * fVar3 * fVar25);
                *(int *)(lVar10 + 0x2f0) = iVar7;
                *(int *)(lVar10 + 0x2ec) = iVar7 + 1;
              }
            }
            else {
LAB_006d0ce4:
              uVar23 = uVar23 + 1;
            }
          }
          if ((*(int *)(*(GJGameLevel **)(this + 0x8a0) + 0x364) == 2) &&
             (cVar4 = GJGameLevel::areCoinsVerified(*(GJGameLevel **)(this + 0x8a0)), cVar4 != '\0')
             ) {
            lVar10 = *(long *)(this + 0x8a0);
            *(undefined1 *)(lVar10 + 0x20c) = 1;
            iVar7 = rand();
            PVar5 = this[0x3308];
            iVar7 = (int)((float)iVar7 * DAT_006d1700 * DAT_006d1704);
            *(int *)(lVar10 + 0x208) = iVar7;
            *(int *)(lVar10 + 0x204) = iVar7 + 1;
            if (PVar5 != (PlayLayer)0x0) {
              lVar10 = *(long *)(this + 0x8a0);
              GJBaseGameLayer::getRecordString(SUB81(this,0));
                    /* try { // try from 006d0fb4 to 006d0fb7 has its CatchHandler @ 006d1638 */
              FUN_00e163d4(lVar10 + 0x178,&local_10);
              if ((undefined *)(local_10 + -0x18) != PTR_DAT_0132efe8) {
                FUN_006c93b8((undefined *)(local_10 + -0x18),&local_18);
              }
            }
          }
          if (this[0x379d] != (PlayLayer)0x0) goto LAB_006d0fe0;
        }
LAB_006d0ed4:
        PVar5 = this[0x3290];
        goto LAB_006d0cf4;
      }
    }
    else if (this[0x379d] == (PlayLayer)0x0) goto LAB_006d0ed4;
  }
  else if (this[0x379d] == (PlayLayer)0x0) {
LAB_006d0cf4:
    if ((PVar5 == (PlayLayer)0x0) && (this[0x3836] == (PlayLayer)0x0)) {
      dVar26 = (double)getTempMilliTime();
      GJGameLevel::savePercentage
                (*(GJGameLevel **)(this + 0x8a0),100,(bool)this[0x3250],*(int *)(this + 0x30f0),
                 (int)((dVar26 - *(double *)(this + 0x39b0)) - *(double *)(this + 0x39b8)),
                 (bool)this[0x37a0]);
      if (this[0x3250] == (PlayLayer)0x0) {
        GJBaseGameLayer::getRecordString(SUB81(this,0));
                    /* try { // try from 006d132c to 006d13ab has its CatchHandler @ 006d16d8 */
        iVar7 = GJBaseGameLayer::countCollectedUserCoins((GJBaseGameLayer *)this);
        iVar9 = GJBaseGameLayer::getPlayTimerMilli((GJBaseGameLayer *)this);
        if (this[0x310e] == (PlayLayer)0x0) {
          uVar8 = *(undefined4 *)(this + 0x3568);
          uVar1 = *(undefined4 *)(this + 0x356c);
                    /* try { // try from 006d150c to 006d150f has its CatchHandler @ 006d16d8 */
          FUN_00e18d28(&local_10,&local_28);
                    /* try { // try from 006d153c to 006d153f has its CatchHandler @ 006d1670 */
          GJGameLevel::saveNewScore
                    (*(GJGameLevel **)(this + 0x8a0),iVar9,0,uVar8,uVar1,iVar7,&local_10,
                     *(int *)(*(GJGameLevel **)(this + 0x8a0) + 0x3b8) <= iVar7);
          if ((undefined *)(local_10 + -0x18) != PTR_DAT_0132efe8) {
            FUN_006c93b8((undefined *)(local_10 + -0x18),&local_18);
          }
        }
        else {
          lVar10 = GameManager::sharedState();
          *(undefined4 *)(lVar10 + 0x5d8) = *(undefined4 *)(*(long *)(this + 0x8a0) + 0x368);
          lVar10 = GameManager::sharedState();
          PVar5 = this[0x890];
          *(int *)(lVar10 + 0x5dc) = iVar9;
          if (PVar5 == (PlayLayer)0x0) {
                    /* try { // try from 006d1590 to 006d1593 has its CatchHandler @ 006d16d8 */
            lVar10 = GameManager::sharedState();
            *(undefined4 *)(lVar10 + 0x5e0) = 0;
          }
          else {
            iVar24 = *(int *)(this + 0x88c);
            if (*(char *)(*(long *)(this + 0xe08) + 0x19e) == '\0') {
              iVar24 = iVar24 - iVar9;
              *(int *)(this + 0x88c) = iVar24;
            }
            pGVar18 = *(GJGameLevel **)(this + 0x8a0);
            uVar8 = *(undefined4 *)(this + 0x3568);
            uVar1 = *(undefined4 *)(this + 0x356c);
            FUN_00e18d28(&local_20,&local_28);
                    /* try { // try from 006d13cc to 006d13cf has its CatchHandler @ 006d16e0 */
            GJGameLevel::saveNewScore(pGVar18,iVar24,1,uVar8,uVar1,iVar7,&local_20,0);
            if ((undefined *)(local_20 + -0x18) != PTR_DAT_0132efe8) {
              FUN_006c93b8((undefined *)(local_20 + -0x18),&local_10);
            }
                    /* try { // try from 006d13e4 to 006d140f has its CatchHandler @ 006d16d8 */
            lVar10 = GameManager::sharedState();
            *(undefined4 *)(lVar10 + 0x5e0) = *(undefined4 *)(this + 0x88c);
          }
          uVar8 = *(undefined4 *)(this + 0x356c);
          pGVar18 = *(GJGameLevel **)(this + 0x8a0);
          uVar1 = *(undefined4 *)(this + 0x3568);
          FUN_00e18d28(&local_18,&local_28);
                    /* try { // try from 006d1430 to 006d1433 has its CatchHandler @ 006d16b4 */
          GJGameLevel::saveNewScore(pGVar18,iVar9,0,uVar1,uVar8,iVar7,&local_18,0);
          if ((undefined *)(local_18 + -0x18) != PTR_DAT_0132efe8) {
            FUN_006c93b8((undefined *)(local_18 + -0x18),&local_10);
          }
        }
        if ((undefined *)(local_28 + -0x18) != PTR_DAT_0132efe8) {
          if (PTR_pthread_create_0132c8e8 == (undefined *)0x0) {
            iVar7 = *(int *)(local_28 + -8);
            *(int *)(local_28 + -8) = iVar7 + -1;
          }
          else {
            piVar17 = (int *)(local_28 + -8);
            do {
              iVar7 = *piVar17;
              cVar4 = '\x01';
              bVar2 = (bool)ExclusiveMonitorPass(piVar17,0x10);
              if (bVar2) {
                *piVar17 = iVar7 + -1;
                cVar4 = ExclusiveMonitorsStatus();
              }
            } while (cVar4 != '\0');
          }
          if (iVar7 < 1) {
            operator_delete((undefined *)(local_28 + -0x18));
          }
        }
        if (*(int *)(*(long *)(this + 0x8a0) + 0x364) == 1) goto LAB_006d1154;
      }
      else {
        if (*(int *)(*(long *)(this + 0x8a0) + 0x364) != 1) goto LAB_006d0d00;
LAB_006d1154:
        this_02 = (GameManager *)GameManager::sharedState();
        GameManager::reportPercentageForLevel
                  (this_02,*(int *)(*(long *)(this + 0x8a0) + 0x148) -
                           *(int *)(*(long *)(this + 0x8a0) + 0x14c),100,(bool)this[0x3250]);
      }
      if (this[0x3250] == (PlayLayer)0x0) {
        lVar10 = *(long *)(this + 0x8a0);
        if (*(int *)(lVar10 + 0x364) != 2) {
          if (0 < *(int *)(lVar10 + 0x2b0) - *(int *)(lVar10 + 0x2b4)) {
            pGVar16 = (GameStatsManager *)GameStatsManager::sharedState();
            cVar4 = GameStatsManager::hasCompletedStarLevel(pGVar16,*(GJGameLevel **)(this + 0x8a0))
            ;
            if (cVar4 == '\0') {
              this[0x395c] = (PlayLayer)0x1;
            }
            pGVar16 = (GameStatsManager *)GameStatsManager::sharedState();
            iVar7 = GameStatsManager::awardCurrencyForLevel(pGVar16,*(GJGameLevel **)(this + 0x8a0))
            ;
            *(int *)(this + 0x3960) = iVar7;
            lVar10 = *(long *)(this + 0x8a0);
            if ((0 < *(int *)(lVar10 + 0x294) - *(int *)(lVar10 + 0x298)) ||
               (*(char *)(lVar10 + 0x1f1) != '\0')) {
              pGVar16 = (GameStatsManager *)GameStatsManager::sharedState();
              uVar8 = GameStatsManager::awardDiamondsForLevel
                                (pGVar16,*(GJGameLevel **)(this + 0x8a0));
              *(undefined4 *)(this + 0x3964) = uVar8;
              iVar7 = *(int *)(this + 0x3960);
            }
            if (0 < iVar7) {
              pGVar16 = (GameStatsManager *)GameStatsManager::sharedState();
              PVar5 = (PlayLayer)GameStatsManager::awardSecretKey(pGVar16);
              this[0x3968] = PVar5;
            }
          }
          GJBaseGameLayer::processItems((GJBaseGameLayer *)this);
          pGVar16 = (GameStatsManager *)GameStatsManager::sharedState();
          GameStatsManager::completedLevel(pGVar16,*(GJGameLevel **)(this + 0x8a0));
          pGVar16 = (GameStatsManager *)GameStatsManager::sharedState();
          GameStatsManager::checkCoinAchievement(pGVar16,*(GJGameLevel **)(this + 0x8a0));
          if ((this[0x3250] != (PlayLayer)0x0) ||
             (lVar10 = *(long *)(this + 0x8a0), *(int *)(lVar10 + 0x364) != 2)) goto LAB_006d0d00;
        }
        *(byte *)(lVar10 + 700) = (byte)this[0x394c] ^ 1;
      }
    }
LAB_006d0d00:
    commitJumps(this);
    lVar10 = *(long *)(this + 0x8a0);
    if ((((*(char *)(lVar10 + 0x3f8) != '\0') || (*(char *)(lVar10 + 0x3f9) != '\0')) &&
        (*(int *)(lVar10 + 0x364) != 2)) &&
       ((*(int *)(lVar10 + 0x2a0) - *(int *)(lVar10 + 0x2a4) == 1 &&
        (cVar4 = PlatformToolbox::isNetworkAvailable(), cVar4 != '\0')))) {
      lVar10 = *(long *)(this + 0x8a0);
      if (*(char *)(lVar10 + 0x3f8) != '\0') {
        pGVar15 = (GameLevelManager *)GameLevelManager::sharedState();
        GameLevelManager::getLevelLeaderboard(pGVar15,*(undefined8 *)(this + 0x8a0),4,0);
        lVar10 = *(long *)(this + 0x8a0);
      }
      if (*(char *)(lVar10 + 0x3f9) != '\0') {
        pGVar15 = (GameLevelManager *)GameLevelManager::sharedState();
        GameLevelManager::getLevelLeaderboard(pGVar15,*(undefined8 *)(this + 0x8a0),4,1);
      }
    }
    fVar3 = DAT_006d1708;
    if (cVar21 == '\0') {
      iVar7 = 0;
      do {
        fVar25 = (float)iVar7;
        iVar7 = iVar7 + 1;
        pCVar13 = (CCFiniteTimeAction *)cocos2d::CCDelayTime::create(fVar25 * fVar3);
        uVar11 = cocos2d::CCCallFunc::create
                           ((CCCallFunc *)this,(CCObject *)PTR_spawnCircle_0132b0c0,
                            (_func_void *)0x0);
        pCVar14 = (CCAction *)cocos2d::CCSequence::create(pCVar13,uVar11,0);
        cocos2d::CCNode::runAction((CCNode *)this,pCVar14);
      } while (iVar7 != 5);
      plVar12 = (long *)CCCircleWave::create(10.0,DAT_006d170c,0.5,false);
      lVar10 = *(long *)(this + 0xdf8);
      *(undefined4 *)((long)plVar12 + 0x164) = 4;
      uVar20 = *(undefined1 *)(lVar10 + 0xa5a);
      uVar19 = *(undefined1 *)(lVar10 + 0xa5b);
      *(undefined1 *)((long)plVar12 + 0x156) = *(undefined1 *)(lVar10 + 0xa5c);
      *(undefined1 *)((long)plVar12 + 0x154) = uVar20;
      *(undefined1 *)((long)plVar12 + 0x155) = uVar19;
      pcVar22 = *(code **)(*plVar12 + 0xb8);
      getEndPosition();
      (*pcVar22)(plVar12,&local_10);
      (**(code **)(**(long **)(this + 0x1030) + 0x1c0))(*(long **)(this + 0x1030),plVar12,0);
    }
    if (this[0x3250] == (PlayLayer)0x0) {
      showCompleteEffect(this);
    }
    else {
      pCVar13 = (CCFiniteTimeAction *)cocos2d::CCDelayTime::create(DAT_006d1710);
      uVar11 = cocos2d::CCCallFunc::create
                         ((CCCallFunc *)this,(CCObject *)PTR_showCompleteText_0132dce8,
                          (_func_void *)0x0);
      pCVar14 = (CCAction *)cocos2d::CCSequence::create(pCVar13,uVar11,0);
      cocos2d::CCNode::runAction((CCNode *)this,pCVar14);
    }
    goto LAB_006d0e38;
  }
LAB_006d0fe0:
  onQuit(this);
LAB_006d0e38:
  if (local_8 != *(long *)PTR___stack_chk_guard_0132a970) {
                    /* WARNING: Subroutine does not return */
    __stack_chk_fail();
  }
  return;
}


/* END FUNCTION 006d0b5c */

/* SOURCE: Dropbox extraction part-00026.c */
/* ===== 006d1ae8 destroyPlayer ===== */
/* ABI signature: undefined __thiscall destroyPlayer(PlayLayer * this, PlayerObject * param_1, GameObject * param_2) */

/* PlayLayer::destroyPlayer(PlayerObject*, GameObject*) */

void __thiscall PlayLayer::destroyPlayer(PlayLayer *this,PlayerObject *param_1,GameObject *param_2)

{
  bool bVar1;
  PlayLayer PVar2;
  bool bVar3;
  bool bVar4;
  bool bVar5;
  int iVar6;
  char cVar7;
  bool bVar8;
  int iVar9;
  undefined4 uVar10;
  int iVar11;
  int iVar12;
  PlayerObject *pPVar13;
  undefined8 uVar14;
  GameManager *pGVar15;
  long lVar16;
  CCFiniteTimeAction *pCVar17;
  CCAction *pCVar18;
  FMODAudioEngine *pFVar19;
  GameStatsManager *pGVar20;
  DialogObject *pDVar21;
  DialogLayer *pDVar22;
  int *piVar23;
  float fVar24;
  double dVar25;
  undefined1 auStack_30 [8];
  undefined1 auStack_28 [8];
  undefined1 auStack_20 [8];
  long local_18;
  long local_10;
  long local_8;
  
  local_8 = *(long *)PTR___stack_chk_guard_0132a970;
  if (param_1 == (PlayerObject *)0x0) {
    pPVar13 = *(PlayerObject **)(this + 0xdf8);
    param_1 = pPVar13;
  }
  else {
    pPVar13 = *(PlayerObject **)(this + 0xdf8);
  }
  if ((pPVar13[0xa02] != (PlayerObject)0x0) || (this[0x32aa] != (PlayLayer)0x0)) goto LAB_006d1d38;
  if ((param_2 != (GameObject *)0x0) &&
     ((*(long *)(this + 0x3768) != 0 &&
      (*(int *)(param_2 + 900) == *(int *)(*(long *)(this + 0x3768) + 900))))) {
    this[0x37a0] = (PlayLayer)0x1;
    goto LAB_006d1d38;
  }
  cocos2d::CCNode::stopActionByTag((CCNode *)this,0x14);
  (**(code **)(*(long *)this + 0x588))(0x3f800000,this);
  commitJumps(this);
  GJEffectManager::playerDied(*(GJEffectManager **)(this + 0x9a8));
  *(undefined4 *)(this + 0x894) = 0;
  if (this[0x3250] == (PlayLayer)0x0) {
    pGVar15 = (GameManager *)GameManager::sharedState();
    cVar7 = GameManager::getGameVariable(pGVar15,"0014");
    if (cVar7 == '\0') {
      GJBaseGameLayer::shakeCamera((GJBaseGameLayer *)this,DAT_006d23b8,1.0,0.0);
    }
  }
  this[0x32a8] = (PlayLayer)0x1;
  if (this[0x38c9] == (PlayLayer)0x0) {
    iVar9 = *(int *)(*(long *)(this + 0x8a0) + 0x148) - *(int *)(*(long *)(this + 0x8a0) + 0x14c);
    if ((((iVar9 == 1) || (iVar9 == 0x3e9)) && (*(char *)(*(long *)(this + 0xdf8) + 0xa58) == '\0'))
       && (1 < *(int *)(this + 0x30f4))) {
      showHint(this);
      if (this[0x38c9] != (PlayLayer)0x0) goto LAB_006d1bd4;
      iVar9 = *(int *)(*(long *)(this + 0x8a0) + 0x148) - *(int *)(*(long *)(this + 0x8a0) + 0x14c);
    }
    if (((iVar9 == 3) || (iVar9 == 0x3eb)) &&
       ((*(char *)(*(long *)(this + 0xdf8) + 0xa59) == '\0' && (1 < *(int *)(this + 0x30f4))))) {
      showHint(this);
    }
  }
LAB_006d1bd4:
  this[0x32aa] = (PlayLayer)0x1;
  if ((this[0x3762] != (PlayLayer)0x0) &&
     (cVar7 = (**(code **)(**(long **)(this + 0x3750) + 0x150))(*(long **)(this + 0x3750)),
     cVar7 == '\0')) {
    toggleDebugDraw(this);
  }
  PlayerObject::playerDestroyed(param_1,false);
  if (this[0x412] != (PlayLayer)0x0) {
    pPVar13 = (PlayerObject *)GJBaseGameLayer::getOtherPlayer((GJBaseGameLayer *)this,param_1);
    GJBaseGameLayer::playExitDualEffect((GJBaseGameLayer *)this,pPVar13);
    PlayerObject::playerDestroyed(pPVar13,true);
  }
  iVar9 = getCurrentPercentInt(this);
  if ((this[0x3290] == (PlayLayer)0x0) && (this[0x310e] == (PlayLayer)0x0)) {
    PVar2 = this[0x3250];
    if (iVar9 < 0) {
      iVar9 = 0;
    }
    if (99 < iVar9) {
      iVar9 = 99;
    }
    if (PVar2 == (PlayLayer)0x0) {
      bVar4 = true;
      iVar11 = GJGameLevel::getNormalPercent(*(GJGameLevel **)(this + 0x8a0));
      PVar2 = this[0x3250];
      if (iVar9 <= iVar11) goto LAB_006d1e88;
    }
    else {
LAB_006d1e88:
      bVar4 = false;
    }
    bVar5 = false;
    if ((((PVar2 == (PlayLayer)0x0) &&
         (lVar16 = *(long *)(this + 0x8a0),
         iVar9 <= *(int *)(lVar16 + 0x25c) - *(int *)(lVar16 + 0x260))) &&
        (this[0x3954] != (PlayLayer)0x0)) &&
       ((!bVar4 && (bVar5 = bVar4, *(int *)(lVar16 + 0x268) - *(int *)(lVar16 + 0x26c) < iVar9)))) {
      bVar4 = true;
      bVar5 = bVar4;
    }
    dVar25 = (double)getTempMilliTime();
    GJGameLevel::savePercentage
              (*(GJGameLevel **)(this + 0x8a0),iVar9,(bool)this[0x3250],*(int *)(this + 0x30f0),
               (int)((dVar25 - *(double *)(this + 0x39b0)) - *(double *)(this + 0x39b8)),
               (bool)this[0x37a0]);
    if (*(int *)(*(long *)(this + 0x8a0) + 0x364) == 1) {
      pGVar15 = (GameManager *)GameManager::sharedState();
      GameManager::reportPercentageForLevel
                (pGVar15,*(int *)(*(long *)(this + 0x8a0) + 0x148) -
                         *(int *)(*(long *)(this + 0x8a0) + 0x14c),iVar9,(bool)this[0x3250]);
    }
    if (this[0x3250] == (PlayLayer)0x0) {
      if ((0 < *(int *)(*(long *)(this + 0x8a0) + 0x2b0) - *(int *)(*(long *)(this + 0x8a0) + 0x2b4)
          ) && (this[0x310e] == (PlayLayer)0x0)) {
        pGVar20 = (GameStatsManager *)GameStatsManager::sharedState();
        iVar9 = GameStatsManager::awardCurrencyForLevel(pGVar20,*(GJGameLevel **)(this + 0x8a0));
        lVar16 = *(long *)(this + 0x8a0);
        if ((*(int *)(lVar16 + 0x294) - *(int *)(lVar16 + 0x298) < 1) &&
           (*(char *)(lVar16 + 0x1f1) == '\0')) {
          iVar11 = 0;
          bVar3 = 0 < iVar9;
        }
        else {
          pGVar20 = (GameStatsManager *)GameStatsManager::sharedState();
          iVar11 = GameStatsManager::awardDiamondsForLevel(pGVar20,*(GJGameLevel **)(this + 0x8a0));
          bVar3 = 0 < iVar9 + iVar11;
        }
        goto LAB_006d1c24;
      }
      bVar3 = false;
      iVar11 = 0;
      iVar9 = 0;
      goto LAB_006d1d84;
    }
    bVar3 = false;
    iVar11 = 0;
    iVar9 = 0;
    iVar12 = 0;
    iVar6 = 0;
    if (this[0x516] != (PlayLayer)0x0) goto LAB_006d1c34;
LAB_006d1da0:
    iVar11 = iVar6;
    iVar9 = iVar12;
    if (this[0x3251] != (PlayLayer)0x0) {
LAB_006d1da8:
      pFVar19 = (FMODAudioEngine *)FMODAudioEngine::sharedEngine();
      FMODAudioEngine::pauseAllMusic(pFVar19,false);
    }
    pFVar19 = (FMODAudioEngine *)FMODAudioEngine::sharedEngine();
    FMODAudioEngine::stopAllEffects(pFVar19);
  }
  else {
    bVar3 = false;
    iVar11 = 0;
    iVar9 = 0;
    bVar5 = false;
    bVar4 = false;
LAB_006d1c24:
    if (this[0x3250] == (PlayLayer)0x0) {
LAB_006d1d84:
      uVar10 = getCurrentPercentInt(this);
      *(undefined4 *)(this + 0x3958) = uVar10;
      if (this[0x516] == (PlayLayer)0x0) {
        iVar12 = iVar9;
        iVar6 = iVar11;
        if (this[0x3250] != (PlayLayer)0x0) goto LAB_006d1da0;
        goto LAB_006d1da8;
      }
    }
    else {
      iVar12 = iVar9;
      iVar6 = iVar11;
      if (this[0x516] == (PlayLayer)0x0) goto LAB_006d1da0;
    }
  }
LAB_006d1c34:
  if (this[0x51c] == (PlayLayer)0x0) {
    uVar14 = FMODAudioEngine::sharedEngine();
    FUN_00e153b8(&local_10,"explode_11.ogg",auStack_20);
                    /* try { // try from 006d1c70 to 006d1c73 has its CatchHandler @ 006d2334 */
    FMODAudioEngine::playEffect(0x3f800000,0,DAT_006d23b4,uVar14,&local_10);
    if ((undefined *)(local_10 + -0x18) != PTR_DAT_0132efe8) {
      if (PTR_pthread_create_0132c8e8 == (undefined *)0x0) {
        iVar12 = *(int *)(local_10 + -8);
        *(int *)(local_10 + -8) = iVar12 + -1;
      }
      else {
        piVar23 = (int *)(local_10 + -8);
        do {
          iVar12 = *piVar23;
          cVar7 = '\x01';
          bVar1 = (bool)ExclusiveMonitorPass(piVar23,0x10);
          if (bVar1) {
            *piVar23 = iVar12 + -1;
            cVar7 = ExclusiveMonitorsStatus();
          }
        } while (cVar7 != '\0');
      }
      if (iVar12 < 1) {
        operator_delete((undefined *)(local_10 + -0x18));
      }
    }
  }
  pGVar15 = (GameManager *)GameManager::sharedState();
  cVar7 = GameManager::getGameVariable(pGVar15,"0026");
  if ((cVar7 == '\0') && (this[0x3250] == (PlayLayer)0x0)) {
    if (bVar3) {
      showNewBest(this,(bool)(bVar4 ^ 1),iVar9,iVar11,false,false,false);
    }
    lVar16 = GameManager::sharedState();
    UILayer::disableMenu(*(UILayer **)(*(long *)(lVar16 + 0x1d8) + 0x3540));
    fVar24 = *(float *)(this + 0x518);
    *PTR__shouldRefreshBanner_01329d98 = 0;
    if (fVar24 <= 0.5) {
      fVar24 = 0.5;
    }
    pCVar17 = (CCFiniteTimeAction *)cocos2d::CCDelayTime::create(fVar24);
    uVar14 = cocos2d::CCCallFunc::create
                       ((CCCallFunc *)this,(CCObject *)PTR_showRetryLayer_0132b9a0,(_func_void *)0x0
                       );
    pCVar18 = (CCAction *)cocos2d::CCSequence::create(pCVar17,uVar14,0);
    cocos2d::CCNode::runAction((CCNode *)this,pCVar18);
    goto LAB_006d1d38;
  }
  this[0x3956] = (PlayLayer)0x1;
  pGVar15 = (GameManager *)GameManager::sharedState();
  cVar7 = GameManager::getGameVariable(pGVar15,"0052");
  if (cVar7 == '\0') {
    fVar24 = 1.0;
  }
  else {
    fVar24 = 0.5;
  }
  if (fVar24 < *(float *)(this + 0x518)) {
    fVar24 = *(float *)(this + 0x518);
  }
  if ((bVar3) || (bVar4)) {
    pGVar15 = (GameManager *)GameManager::sharedState();
    bVar1 = false;
    cVar7 = GameManager::getUGV(pGVar15,"17");
    if (cVar7 == '\0') {
      pGVar20 = (GameStatsManager *)GameStatsManager::sharedState();
      iVar12 = GameStatsManager::getStat(pGVar20,"14");
      bVar1 = 500 < iVar12;
    }
    pGVar20 = (GameStatsManager *)GameStatsManager::sharedState();
    bVar8 = (bool)GameStatsManager::awardSecretKey(pGVar20);
    showNewBest(this,(bool)(bVar4 ^ 1),iVar9,iVar11,bVar8,bVar1,bVar5);
    if (fVar24 < DAT_006d23b0) {
      fVar24 = DAT_006d23b0;
    }
    if (bVar3) {
      if (!bVar1) {
        cocos2d::CCNode::stopActionByTag((CCNode *)this,0x10);
        goto LAB_006d1d38;
      }
    }
    else if (!bVar1) goto LAB_006d1df8;
    pGVar15 = (GameManager *)GameManager::sharedState();
    GameManager::setUGV(pGVar15,"17",true);
    FUN_00e153b8(&local_18,"The Shopkeeper",auStack_30);
                    /* try { // try from 006d2154 to 006d2157 has its CatchHandler @ 006d23a4 */
    FUN_00e153b8(&local_10,"I see you have a lot of <cl>orbs</c>. You should visit my <cy>shop</c>!"
                 ,auStack_28);
                    /* try { // try from 006d2174 to 006d217f has its CatchHandler @ 006d2360 */
    pDVar21 = (DialogObject *)DialogObject::create(0x3f800000,&local_18,&local_10,5,0,DAT_00fa3590);
    pDVar22 = (DialogLayer *)DialogLayer::create(pDVar21,1);
    if ((undefined *)(local_10 + -0x18) != PTR_DAT_0132efe8) {
      if (PTR_pthread_create_0132c8e8 == (undefined *)0x0) {
        iVar9 = *(int *)(local_10 + -8);
        *(int *)(local_10 + -8) = iVar9 + -1;
      }
      else {
        piVar23 = (int *)(local_10 + -8);
        do {
          iVar9 = *piVar23;
          cVar7 = '\x01';
          bVar3 = (bool)ExclusiveMonitorPass(piVar23,0x10);
          if (bVar3) {
            *piVar23 = iVar9 + -1;
            cVar7 = ExclusiveMonitorsStatus();
          }
        } while (cVar7 != '\0');
      }
      if (iVar9 < 1) {
        operator_delete((undefined *)(local_10 + -0x18));
      }
    }
    if ((undefined *)(local_18 + -0x18) != PTR_DAT_0132efe8) {
      if (PTR_pthread_create_0132c8e8 == (undefined *)0x0) {
        iVar9 = *(int *)(local_18 + -8);
        *(int *)(local_18 + -8) = iVar9 + -1;
      }
      else {
        piVar23 = (int *)(local_18 + -8);
        do {
          iVar9 = *piVar23;
          cVar7 = '\x01';
          bVar3 = (bool)ExclusiveMonitorPass(piVar23,0x10);
          if (bVar3) {
            *piVar23 = iVar9 + -1;
            cVar7 = ExclusiveMonitorsStatus();
          }
        } while (cVar7 != '\0');
      }
      if (iVar9 < 1) {
        operator_delete((undefined *)(local_18 + -0x18));
      }
    }
    (**(code **)(*(long *)this + 0x1c0))(this,pDVar22,100);
    (**(code **)(*(long *)pDVar22 + 0x480))(pDVar22,0);
    *(PlayLayer **)(pDVar22 + 0x270) = this + 0x3790;
    DialogLayer::updateChatPlacement(pDVar22,1);
    DialogLayer::animateIn(pDVar22,4);
    cocos2d::CCNode::stopActionByTag((CCNode *)this,0x10);
  }
  else {
LAB_006d1df8:
    cocos2d::CCNode::stopActionByTag((CCNode *)this,0x10);
    pCVar17 = (CCFiniteTimeAction *)cocos2d::CCDelayTime::create(fVar24);
    uVar14 = cocos2d::CCCallFunc::create
                       ((CCCallFunc *)this,(CCObject *)PTR_delayedResetLevel_0132d5a8,
                        (_func_void *)0x0);
    pCVar18 = (CCAction *)cocos2d::CCSequence::create(pCVar17,uVar14,0);
    (**(code **)(*(long *)pCVar18 + 0x48))(pCVar18,0x10);
    cocos2d::CCNode::runAction((CCNode *)this,pCVar18);
  }
LAB_006d1d38:
  if (local_8 != *(long *)PTR___stack_chk_guard_0132a970) {
                    /* WARNING: Subroutine does not return */
    __stack_chk_fail();
  }
  return;
}


/* END FUNCTION 006d1ae8 */

/* SOURCE: Dropbox extraction part-00026.c */
/* ===== 006d2528 fullReset ===== */
/* ABI signature: undefined __thiscall fullReset(PlayLayer * this) */

/* PlayLayer::fullReset() */

void __thiscall PlayLayer::fullReset(PlayLayer *this)

{
  PlayLayer PVar1;
  long lVar2;
  code *pcVar3;
  long *plVar4;
  float local_18;
  float local_14;
  CCPoint aCStack_10 [8];
  long local_8;
  
  local_8 = *(long *)PTR___stack_chk_guard_0132a970;
  cocos2d::CCDirector::sharedDirector();
  cocos2d::CCDirector::getWinSize();
  lVar2 = *(long *)(this + 0xe00);
  PVar1 = this[0x3250];
  *(undefined8 *)(this + 0x3b8) = 0;
  *(undefined8 *)(this + 0x3c8) = 0;
  *(undefined8 *)(this + 0x3c0) = 0;
  *(undefined8 *)(*(long *)(this + 0xdf8) + 0xa70) = 0;
  *(undefined8 *)(lVar2 + 0xa70) = *(undefined8 *)(this + 0x3b8);
  *(undefined4 *)(this + 0x30f4) = 0;
  *(undefined4 *)(this + 0x3948) = 0;
  this[0x31e0] = (PlayLayer)0x1;
  this[0x3291] = (PlayLayer)0x1;
  if (PVar1 == (PlayLayer)0x0) {
    resetLevelFromStart(this);
  }
  else {
    togglePracticeMode(this,false);
  }
  plVar4 = *(long **)(this + 0x38b8);
  pcVar3 = *(code **)(*plVar4 + 0xb8);
  cocos2d::CCPoint::CCPoint
            (aCStack_10,*(float *)(this + 0x400) + local_18 * 0.5,
             *(float *)(this + 0x404) + local_14 * 0.5 + DAT_006d2624);
  (*pcVar3)(plVar4,aCStack_10);
  if (local_8 != *(long *)PTR___stack_chk_guard_0132a970) {
                    /* WARNING: Subroutine does not return */
    __stack_chk_fail();
  }
  return;
}


/* END FUNCTION 006d2528 */

/* SOURCE: Dropbox extraction part-00026.c */
/* ===== 006d2644 pauseGame ===== */
/* ABI signature: undefined __thiscall pauseGame(PlayLayer * this, bool param_1) */

/* PlayLayer::pauseGame(bool) */

void __thiscall PlayLayer::pauseGame(PlayLayer *this,bool param_1)

{
  char cVar1;
  long lVar2;
  long *plVar3;
  undefined8 uVar4;
  
  cVar1 = canPauseGame(this);
  if ((cVar1 == '\0') || (lVar2 = AppDelegate::get(), *(char *)(lVar2 + 0x11) != '\0')) {
    return;
  }
  (**(code **)(*(long *)this + 0x590))(0x3f800000,this);
  this[0x39c7] = (PlayLayer)0x1;
  *(undefined8 *)(this + 0x3970) = 0;
  *(undefined8 *)(this + 0x3978) = 0;
  *(undefined8 *)(this + 0x3980) = 0;
  uVar4 = getTempMilliTime();
  *(undefined8 *)(this + 0x39a8) = uVar4;
  lVar2 = cocos2d::CCDirector::sharedDirector();
  *(undefined1 *)(lVar2 + 0xaa) = 0;
  PlatformToolbox::showCursor();
  GJBaseGameLayer::processQueuedButtons((GJBaseGameLayer *)this,0.0,true);
  PlayerObject::releaseAllButtons(*(PlayerObject **)(this + 0xdf8));
  GJBaseGameLayer::pauseAudio();
  GameManager::sharedState();
  PlayerObject::releaseAllButtons(*(PlayerObject **)(this + 0xdf8));
  UILayer::resetAllButtons(*(UILayer **)(this + 0x3540));
  UILayer::toggleMenuVisibility(*(UILayer **)(this + 0x3540),false);
  uVar4 = PauseLayer::create(param_1);
  plVar3 = (long *)(**(code **)(*(long *)this + 0x1f0))(this);
  (**(code **)(*plVar3 + 0x1c0))(plVar3,uVar4,10);
  (**(code **)(*(long *)this + 0x2c0))(this);
  return;
}


/* END FUNCTION 006d2644 */

/* SOURCE: Dropbox extraction part-00026.c */
/* ===== 006d28ac resume ===== */
/* ABI signature: undefined __thiscall resume(PlayLayer * this) */

/* PlayLayer::resume() */

void __thiscall PlayLayer::resume(PlayLayer *this)

{
  char cVar1;
  long lVar2;
  FMODAudioEngine *pFVar3;
  long *plVar4;
  GameManager *pGVar5;
  long lVar6;
  float fVar7;
  double dVar8;
  
  lVar2 = AppDelegate::get();
  if (*(char *)(lVar2 + 0x11) != '\0') {
    if (this[0x32aa] == (PlayLayer)0x0) {
      GJBaseGameLayer::preResumeGame((GJBaseGameLayer *)this);
      this[0x3746] = (PlayLayer)0x1;
    }
    else {
      pFVar3 = (FMODAudioEngine *)FMODAudioEngine::sharedEngine();
      FMODAudioEngine::resumeAllAudio(pFVar3);
      FMODAudioEngine::sharedEngine();
      FMOD::System::update();
    }
    fVar7 = (float)PlatformToolbox::getDeviceRefreshRate();
    plVar4 = (long *)cocos2d::CCDirector::sharedDirector();
    (**(code **)(*plVar4 + 0x60))((double)(1.0 / fVar7));
    pFVar3 = (FMODAudioEngine *)FMODAudioEngine::sharedEngine();
    fVar7 = (float)FMODAudioEngine::getBackgroundMusicVolume(pFVar3);
    this[0x39c7] = (PlayLayer)0x0;
    this[0x3890] = (PlayLayer)(fVar7 <= 0.0);
    lVar2 = cocos2d::CCDirector::sharedDirector();
    *(undefined1 *)(lVar2 + 0xaa) = 1;
    pGVar5 = (GameManager *)GameManager::sharedState();
    cVar1 = GameManager::getGameVariable(pGVar5,"0128");
    if (cVar1 == '\0') {
      pGVar5 = (GameManager *)GameManager::sharedState();
      cVar1 = GameManager::getGameVariable(pGVar5,"0024");
      if (cVar1 == '\0') {
        PlatformToolbox::hideCursor();
      }
    }
    else {
      PlatformToolbox::toggleLockCursor(true);
    }
    lVar2 = AppDelegate::get();
    lVar6 = *(long *)this;
    *(undefined1 *)(lVar2 + 0x11) = 0;
    (**(code **)(lVar6 + 0x2b0))(this);
    PlayerObject::releaseAllButtons(*(PlayerObject **)(this + 0xdf8));
    UILayer::refreshDpad(*(UILayer **)(this + 0x3540));
    UILayer::resetAllButtons(*(UILayer **)(this + 0x3540));
    UILayer::toggleMenuVisibility(*(UILayer **)(this + 0x3540),true);
    dVar8 = (double)getTempMilliTime();
    *(double *)(this + 0x39b8) = *(double *)(this + 0x39b8) + (dVar8 - *(double *)(this + 0x39a8));
  }
  return;
}


/* END FUNCTION 006d28ac */

/* SOURCE: Dropbox extraction part-00027.c */
/* ===== 006d7cb0 createObjectsFromSetupFinished ===== */
/* ABI signature: undefined __thiscall createObjectsFromSetupFinished(PlayLayer * this) */

/* PlayLayer::createObjectsFromSetupFinished() */

void __thiscall PlayLayer::createObjectsFromSetupFinished(PlayLayer *this)

{
  char cVar1;
  float fVar2;
  bool bVar3;
  bool bVar4;
  int iVar5;
  uint uVar6;
  EnhancedGameObject *this_00;
  ulong uVar7;
  undefined8 *puVar8;
  CCDirector *pCVar9;
  long *plVar10;
  CCPoint *pCVar11;
  int *piVar12;
  long lVar13;
  ulong uVar14;
  undefined8 *puVar15;
  uint uVar16;
  code *pcVar17;
  long *plVar18;
  long *plVar19;
  float fVar20;
  float fVar21;
  CCPoint local_10;
  undefined1 uStack_f;
  undefined1 uStack_e;
  undefined5 uStack_d;
  long local_8;
  
  local_8 = *(long *)PTR___stack_chk_guard_0132a970;
  if ((*(CCArray **)(this + 0x37c0) != (CCArray *)0x0) &&
     (iVar5 = cocos2d::CCArray::count(*(CCArray **)(this + 0x37c0)), iVar5 != 0)) {
    qsort(*(void **)(*(uint **)(*(long *)(this + 0x37c0) + 0x38) + 4),
          (ulong)**(uint **)(*(long *)(this + 0x37c0) + 0x38),8,
          (__compar_fn_t)PTR_xCompRealPos_0132cc50);
    uVar16 = 0;
    while ((uVar6 = cocos2d::CCArray::count(*(CCArray **)(this + 0x37c0)), uVar16 < uVar6 &&
           ((int)uVar16 < 3))) {
      this_00 = (EnhancedGameObject *)
                cocos2d::CCArray::objectAtIndex(*(CCArray **)(this + 0x37c0),uVar16);
      *(uint *)(this_00 + 0x6f0) = uVar16 + 1;
      EnhancedGameObject::updateUserCoin(this_00);
      uVar16 = uVar16 + 1;
    }
  }
  if (this[0x310e] == (PlayLayer)0x0) {
    pCVar9 = (CCDirector *)cocos2d::CCDirector::sharedDirector();
    fVar20 = (float)cocos2d::CCDirector::getScreenRight(pCVar9);
    fVar2 = DAT_006d8090;
    fVar21 = *(float *)(this + 0x38b0) + DAT_006d808c;
    if (fVar21 <= fVar20 + DAT_006d8090) {
      pCVar9 = (CCDirector *)cocos2d::CCDirector::sharedDirector();
      fVar21 = (float)cocos2d::CCDirector::getScreenRight(pCVar9);
      fVar21 = fVar21 + fVar2;
    }
    *(float *)(this + 0x3280) = fVar21;
    *(float *)(this + 0x385c) = fVar21;
    plVar10 = (long *)EndPortalObject::create();
    *(long **)(this + 0x3288) = plVar10;
    pcVar17 = *(code **)(*plVar10 + 0x548);
    cocos2d::CCPoint::CCPoint(&local_10,*(float *)(this + 0x3280),DAT_006d8094);
    (*pcVar17)(plVar10,&local_10);
    lVar13 = *(long *)(this + 0x3288);
    pcVar17 = *(code **)(*(long *)this + 0x510);
    *(undefined4 *)(lVar13 + 0x408) = 0xb;
    (*pcVar17)(this,lVar13);
    cocos2d::CCArray::addObject(*(CCArray **)(this + 0xe10),*(CCObject **)(this + 0x3288));
    lVar13 = *(long *)(this + 0xdf8);
    uStack_f = *(undefined1 *)(lVar13 + 0xa5b);
    uStack_e = *(undefined1 *)(lVar13 + 0xa5c);
    local_10 = *(CCPoint *)(lVar13 + 0xa5a);
    EndPortalObject::updateColors
              (*(EndPortalObject **)(this + 0x3288),
               CONCAT53(uStack_d,*(undefined3 *)(lVar13 + 0xa5a)));
    (**(code **)(**(long **)(this + 0x3288) + 0x148))(*(long **)(this + 0x3288),0);
    pCVar11 = (CCPoint *)(**(code **)(**(long **)(this + 0x3288) + 0xc0))(*(long **)(this + 0x3288))
    ;
    cocos2d::CCPoint::operator=((CCPoint *)(this + 0x3a4c),pCVar11);
  }
  LevelTools::sortSpeedObjects(*(CCArray **)(this + 0x3870),(GJBaseGameLayer *)this);
  GJBaseGameLayer::orderSpawnObjects((GJBaseGameLayer *)this);
  GJBaseGameLayer::updateMaxGameplayY((GJBaseGameLayer *)this);
  plVar19 = *(long **)(this + 0x37a8);
  plVar18 = *(long **)(this + 0x37b0);
  plVar10 = plVar19;
joined_r0x006d7d90:
  if (plVar18 != plVar10) {
    do {
      lVar13 = *plVar10;
      if ((undefined *)(lVar13 + -0x18) != PTR_DAT_0132efe8) {
        if (PTR_pthread_create_0132c8e8 == (undefined *)0x0) {
          iVar5 = *(int *)(lVar13 + -8);
          *(int *)(lVar13 + -8) = iVar5 + -1;
        }
        else {
          piVar12 = (int *)(lVar13 + -8);
          do {
            iVar5 = *piVar12;
            cVar1 = '\x01';
            bVar3 = (bool)ExclusiveMonitorPass(piVar12,0x10);
            if (bVar3) {
              *piVar12 = iVar5 + -1;
              cVar1 = ExclusiveMonitorsStatus();
            }
          } while (cVar1 != '\0');
        }
        if (iVar5 < 1) goto code_r0x006d7ddc;
      }
      plVar10 = plVar10 + 1;
      if (plVar18 == plVar10) break;
    } while( true );
  }
  *(long **)(this + 0x37b0) = plVar19;
  cocos2d::CCArray::removeAllObjects(*(CCArray **)(this + 0x37c0));
  cocos2d::CCObject::release(*(CCObject **)(this + 0x37c0));
  *(undefined8 *)(this + 0x37c0) = 0;
  iVar5 = *(int *)(this + 0x3a38);
  lVar13 = *(long *)(this + 0x39f8) - *(long *)(this + 0x39f0);
  *(int *)(this + 0x3a38) = iVar5 + 1;
  uVar7 = lVar13 * -0x5555555555555555;
  uVar14 = (ulong)(iVar5 + 1);
  if (uVar7 < uVar14) {
    std::vector<cocos2d::_ccColor3B,std::allocator<cocos2d::_ccColor3B>>::_M_default_append
              ((vector<cocos2d::_ccColor3B,std::allocator<cocos2d::_ccColor3B>> *)(this + 0x39f0),
               uVar14 + lVar13 * 0x5555555555555555);
    uVar14 = (ulong)*(int *)(this + 0x3a38);
LAB_006d7e3c:
    lVar13 = *(long *)(this + 0x3a08);
    uVar7 = *(long *)(this + 0x3a10) - lVar13 >> 2;
    bVar4 = uVar7 == uVar14;
    bVar3 = true;
    if (uVar14 <= uVar7) goto LAB_006d7e54;
LAB_006d7ee4:
    std::vector<float,std::allocator<float>>::_M_default_append
              ((vector<float,std::allocator<float>> *)(this + 0x3a08),uVar14 - uVar7);
    lVar13 = *(long *)(this + 0x3a20);
    puVar15 = *(undefined8 **)(this + 0x3a28);
    uVar7 = ((ulong)(long)*(int *)(this + 0x3a38) >> 5) + 1;
    uVar14 = (long)puVar15 - lVar13 >> 3;
    bVar3 = uVar14 <= uVar7;
    if (uVar14 < uVar7) goto LAB_006d7f14;
  }
  else {
    if (uVar7 <= uVar14) goto LAB_006d7e3c;
    *(ulong *)(this + 0x39f8) = *(long *)(this + 0x39f0) + uVar14 * 3;
    lVar13 = *(long *)(this + 0x3a08);
    uVar7 = *(long *)(this + 0x3a10) - lVar13 >> 2;
    bVar3 = uVar14 <= uVar7;
    bVar4 = uVar7 == uVar14;
    if (!bVar3) goto LAB_006d7ee4;
LAB_006d7e54:
    if (bVar3 && !bVar4) {
      *(ulong *)(this + 0x3a10) = lVar13 + uVar14 * 4;
    }
    lVar13 = *(long *)(this + 0x3a20);
    puVar15 = *(undefined8 **)(this + 0x3a28);
    uVar7 = (uVar14 >> 5) + 1;
    uVar14 = (long)puVar15 - lVar13 >> 3;
    bVar3 = uVar14 <= uVar7;
    if (uVar14 < uVar7) {
LAB_006d7f14:
      uVar7 = uVar7 - uVar14;
      if (uVar7 != 0) {
        if ((ulong)(*(long *)(this + 0x3a30) - (long)puVar15 >> 3) < uVar7) {
          FUN_006c9630();
        }
        else {
          puVar8 = puVar15;
          uVar14 = uVar7;
          do {
            if (puVar8 != (undefined8 *)0x0) {
              *puVar8 = 0;
            }
            uVar14 = uVar14 - 1;
            puVar8 = puVar8 + 1;
          } while (uVar14 != 0);
          *(undefined8 **)(this + 0x3a28) = puVar15 + uVar7;
        }
      }
      goto LAB_006d7e8c;
    }
  }
  if (!bVar3) {
    *(ulong *)(this + 0x3a28) = lVar13 + uVar7 * 8;
  }
LAB_006d7e8c:
  if (local_8 != *(long *)PTR___stack_chk_guard_0132a970) {
                    /* WARNING: Subroutine does not return */
    __stack_chk_fail();
  }
  return;
code_r0x006d7ddc:
  plVar10 = plVar10 + 1;
  operator_delete((undefined *)(lVar13 + -0x18));
  goto joined_r0x006d7d90;
}


/* END FUNCTION 006d7cb0 */

/* SOURCE: Dropbox extraction part-00027.c */
/* ===== 006dc1b0 postUpdate ===== */
/* ABI signature: undefined __thiscall postUpdate(PlayLayer * this, float param_1) */

/* PlayLayer::postUpdate(float) */

void __thiscall PlayLayer::postUpdate(PlayLayer *this,float param_1)

{
  uint uVar1;
  long *plVar2;
  uint uVar3;
  
  if (this[0x3908] == (PlayLayer)0x0) {
    AudioEffectsLayer::audioStep(*(AudioEffectsLayer **)(this + 0x32d0),param_1);
  }
  (**(code **)(*(long *)this + 0x498))(param_1,this);
  GJBaseGameLayer::updateLevelColors((GJBaseGameLayer *)this);
  updateProgressbar(this);
  updateInfoLabel(this);
  updateEffectPositions(this);
  uVar3 = 0;
  if (this[0x3458] == (PlayLayer)0x0) {
    return;
  }
  while( true ) {
    uVar1 = cocos2d::CCArray::count(*(CCArray **)(this + 0x1070));
    if (uVar1 <= uVar3) break;
    plVar2 = (long *)cocos2d::CCArray::objectAtIndex(*(CCArray **)(this + 0x1070),uVar3);
    (**(code **)(*plVar2 + 0x148))(plVar2,0);
    uVar3 = uVar3 + 1;
  }
  onQuit(this);
  return;
}


/* END FUNCTION 006dc1b0 */

/* SOURCE: Dropbox extraction part-00027.c */
/* ===== 006dc284 setupHasCompleted ===== */
/* ABI signature: undefined __thiscall setupHasCompleted(PlayLayer * this) */

/* PlayLayer::setupHasCompleted() */

void __thiscall PlayLayer::setupHasCompleted(PlayLayer *this)

{
  uint uVar1;
  undefined1 uVar2;
  undefined1 uVar3;
  bool bVar4;
  PlayLayer PVar5;
  char cVar6;
  int iVar7;
  long lVar8;
  GJEffectManager *this_00;
  GameManager *pGVar9;
  undefined8 uVar10;
  FMODAudioEngine *pFVar11;
  MusicDownloadManager *this_01;
  char *pcVar12;
  CCTexture2D *this_02;
  ObjectToolbox *this_03;
  CCPoint *pCVar13;
  CCFiniteTimeAction *pCVar14;
  CCAction *pCVar15;
  LevelSettingsObject *pLVar16;
  long lVar17;
  int *piVar18;
  undefined *puVar19;
  long *plVar20;
  GameObject *pGVar21;
  code *pcVar22;
  float fVar23;
  float fVar24;
  float local_38;
  float local_34;
  long local_30;
  long local_28;
  CCPoint local_20;
  undefined1 uStack_1f;
  undefined1 uStack_1e;
  undefined5 uStack_1d;
  float local_18;
  float fStack_14;
  float local_10;
  undefined4 local_c;
  long local_8;
  
  local_8 = *(long *)PTR___stack_chk_guard_0132a970;
  cocos2d::CCDirector::sharedDirector();
  cocos2d::CCDirector::getWinSize();
  GJBaseGameLayer::createTextLayers((GJBaseGameLayer *)this);
  GJBaseGameLayer::updateSpecialGroupData((GJBaseGameLayer *)this);
  optimizeColorGroups(this);
  optimizeOpacityGroups(this);
  scanDynamicSaveObjects(this);
  scanActiveSaveObjects(this);
  FUN_00e18d28((CCPoint *)&local_18,*(long *)(this + 0x8a0) + 0x378);
                    /* try { // try from 006dc314 to 006dc317 has its CatchHandler @ 006dcf9c */
  GJBaseGameLayer::updateLayerCapacity((GJBaseGameLayer *)this,(CCPoint *)&local_18);
  lVar8 = CONCAT44(fStack_14,local_18);
  if ((undefined *)(lVar8 + -0x18) != PTR_DAT_0132efe8) {
    if (PTR_pthread_create_0132c8e8 == (undefined *)0x0) {
      iVar7 = *(int *)(lVar8 + -8);
      *(int *)(lVar8 + -8) = iVar7 + -1;
    }
    else {
      piVar18 = (int *)(lVar8 + -8);
      do {
        iVar7 = *piVar18;
        cVar6 = '\x01';
        bVar4 = (bool)ExclusiveMonitorPass(piVar18,0x10);
        if (bVar4) {
          *piVar18 = iVar7 + -1;
          cVar6 = ExclusiveMonitorsStatus();
        }
      } while (cVar6 != '\0');
    }
    if (iVar7 < 1) {
      operator_delete((undefined *)(lVar8 + -0x18));
    }
  }
  GJBaseGameLayer::increaseBatchNodeCapacity((GJBaseGameLayer *)this);
  lVar8 = *(long *)(this + 0xe08);
  if (lVar8 == 0) {
    lVar8 = LevelSettingsObject::create();
    *(long *)(this + 0xe08) = lVar8;
    *(undefined8 *)(lVar8 + 0x180) = *(undefined8 *)(this + 0x8a0);
    cocos2d::CCObject::retain(*(CCObject **)(this + 0xe08));
    lVar8 = *(long *)(this + 0xe08);
  }
  lVar17 = *(long *)(this + 0xe00);
  this_00 = *(GJEffectManager **)(lVar8 + 0x140);
  *(PlayLayer *)(*(long *)(this + 0xdf8) + 0xb40) = this[0x310e];
  *(PlayLayer *)(lVar17 + 0xb40) = this[0x310e];
  lVar8 = GJEffectManager::getColorAction(this_00,0x3ed);
  lVar17 = *(long *)(this + 0xdf8);
  *(undefined4 *)(lVar8 + 0x50) = 0;
  uVar2 = *(undefined1 *)(lVar17 + 0xa5a);
  uVar3 = *(undefined1 *)(lVar17 + 0xa5b);
  *(undefined1 *)(lVar8 + 0x4a) = *(undefined1 *)(lVar17 + 0xa5c);
  *(undefined1 *)(lVar8 + 0x48) = uVar2;
  *(undefined1 *)(lVar8 + 0x49) = uVar3;
  *(undefined1 *)(lVar8 + 0x54) = 1;
  lVar8 = GJEffectManager::getColorAction
                    (*(GJEffectManager **)(*(long *)(this + 0xe08) + 0x140),0x3ee);
  lVar17 = *(long *)(this + 0xdf8);
  *(undefined4 *)(lVar8 + 0x50) = 0;
  uVar2 = *(undefined1 *)(lVar17 + 0xa5d);
  uVar3 = *(undefined1 *)(lVar17 + 0xa5e);
  *(undefined1 *)(lVar8 + 0x4a) = *(undefined1 *)(lVar17 + 0xa5f);
  *(undefined1 *)(lVar8 + 0x48) = uVar2;
  *(undefined1 *)(lVar8 + 0x49) = uVar3;
  *(undefined1 *)(lVar8 + 0x54) = 1;
  lVar8 = GameManager::sharedState();
  if (0 < *(int *)(lVar8 + 0x300) - *(int *)(lVar8 + 0x304)) {
    pGVar9 = (GameManager *)GameManager::sharedState();
    lVar8 = GameManager::sharedState();
    GameManager::loadDeathEffect(pGVar9,*(int *)(lVar8 + 0x300) - *(int *)(lVar8 + 0x304));
  }
  GJBaseGameLayer::createBackground
            ((GJBaseGameLayer *)this,*(int *)(*(long *)(this + 0xe08) + 0x160));
  lVar8 = *(long *)(this + 0xe08);
  if (0 < *(int *)(lVar8 + 0x16c)) {
    GJBaseGameLayer::createMiddleground((GJBaseGameLayer *)this,*(int *)(lVar8 + 0x16c));
    lVar8 = *(long *)(this + 0xe08);
  }
  GJBaseGameLayer::createGroundLayer
            ((GJBaseGameLayer *)this,*(int *)(lVar8 + 0x164),*(int *)(lVar8 + 0x198));
  UILayer::togglePlatformerMode(*(UILayer **)(this + 0x3540),(bool)this[0x310e]);
  lVar8 = *(long *)(this + 0xdf8);
  fStack_14 = (float)*(byte *)(lVar8 + 0xa5b) / DAT_006dd060;
  local_c = 0x3f800000;
  local_18 = (float)*(byte *)(lVar8 + 0xa5a) / DAT_006dd060;
  local_10 = (float)*(byte *)(lVar8 + 0xa5c) / DAT_006dd060;
  (**(code **)(**(long **)(this + 0x32a0) + 0x540))(*(long **)(this + 0x32a0),(CCPoint *)&local_18);
  local_18 = 0.0;
  fStack_14 = 0.0;
  local_10 = 0.0;
  local_c = 0x3f800000;
  (**(code **)(**(long **)(this + 0x32a0) + 0x560))(*(long **)(this + 0x32a0),(CCPoint *)&local_18);
  GJBaseGameLayer::resetPlayer((GJBaseGameLayer *)this);
  uVar10 = FMODAudioEngine::sharedEngine();
  GJGameLevel::getAudioFileName();
                    /* try { // try from 006dc514 to 006dc517 has its CatchHandler @ 006dd02c */
  FMODAudioEngine::loadMusic
            ((FMODAudioEngine *)0x3f800000,0,0x3f800000,uVar10,(CCPoint *)&local_18,1,0,0,
             *(undefined1 *)(*(long *)(this + 0xe08) + 0x15e));
  lVar8 = CONCAT44(fStack_14,local_18);
  if ((undefined *)(lVar8 + -0x18) != PTR_DAT_0132efe8) {
    if (PTR_pthread_create_0132c8e8 == (undefined *)0x0) {
      iVar7 = *(int *)(lVar8 + -8);
      *(int *)(lVar8 + -8) = iVar7 + -1;
    }
    else {
      piVar18 = (int *)(lVar8 + -8);
      do {
        iVar7 = *piVar18;
        cVar6 = '\x01';
        bVar4 = (bool)ExclusiveMonitorPass(piVar18,0x10);
        if (bVar4) {
          *piVar18 = iVar7 + -1;
          cVar6 = ExclusiveMonitorsStatus();
        }
      } while (cVar6 != '\0');
    }
    if (iVar7 < 1) {
      operator_delete((undefined *)(lVar8 + -0x18));
    }
  }
  iVar7 = *(int *)(*(long *)(*(long *)(this + 0xe08) + 0x180) + 0x1c8);
  if ((iVar7 == 0) && (*(int *)(*(long *)(this + 0x8a0) + 0x1c4) < 0x14)) {
    pFVar11 = (FMODAudioEngine *)FMODAudioEngine::sharedEngine();
    FMODAudioEngine::disableMetering(pFVar11);
  }
  else {
    pFVar11 = (FMODAudioEngine *)FMODAudioEngine::sharedEngine();
    FMODAudioEngine::enableMetering(pFVar11);
    this[0x3908] = (PlayLayer)0x1;
    this_01 = (MusicDownloadManager *)MusicDownloadManager::sharedState();
    MusicDownloadManager::incrementPriorityForSong(this_01,iVar7);
  }
  pFVar11 = (FMODAudioEngine *)FMODAudioEngine::sharedEngine();
  fVar23 = (float)FMODAudioEngine::getBackgroundMusicVolume(pFVar11);
  uVar1 = *(uint *)(*(long *)(this + 0x8a0) + 0x1c4);
  this[0x3890] = (PlayLayer)(fVar23 <= 0.0);
  LevelTools::getAudioString((LevelTools *)(ulong)uVar1,(uint)(fVar23 <= 0.0));
                    /* try { // try from 006dc594 to 006dc597 has its CatchHandler @ 006dd054 */
  uVar10 = AudioEffectsLayer::create((CCPoint *)&local_18);
  *(undefined8 *)(this + 0x32d0) = uVar10;
  lVar8 = CONCAT44(fStack_14,local_18);
  if ((undefined *)(lVar8 + -0x18) != PTR_DAT_0132efe8) {
    if (PTR_pthread_create_0132c8e8 == (undefined *)0x0) {
      iVar7 = *(int *)(lVar8 + -8);
      *(int *)(lVar8 + -8) = iVar7 + -1;
    }
    else {
      piVar18 = (int *)(lVar8 + -8);
      do {
        iVar7 = *piVar18;
        cVar6 = '\x01';
        bVar4 = (bool)ExclusiveMonitorPass(piVar18,0x10);
        if (bVar4) {
          *piVar18 = iVar7 + -1;
          cVar6 = ExclusiveMonitorsStatus();
        }
      } while (cVar6 != '\0');
    }
    if (iVar7 < 1) {
      operator_delete((undefined *)(lVar8 + -0x18));
      uVar10 = *(undefined8 *)(this + 0x32d0);
    }
    else {
      uVar10 = *(undefined8 *)(this + 0x32d0);
    }
  }
  (**(code **)(**(long **)(this + 0x1030) + 0x1c0))(*(long **)(this + 0x1030),uVar10,1);
  (**(code **)(**(long **)(this + 0x32d0) + 0x148))(*(long **)(this + 0x32d0),0);
  pGVar9 = (GameManager *)GameManager::sharedState();
  lVar8 = GameManager::sharedState();
  pcVar12 = (char *)GameManager::getFontFile(pGVar9,*(int *)(lVar8 + 0x36c));
  uVar10 = cocos2d::CCLabelBMFont::create("Attempt 1",pcVar12);
  *(undefined8 *)(this + 0x38b8) = uVar10;
  (**(code **)(**(long **)(this + 0x1030) + 0x1c0))(*(long **)(this + 0x1030),uVar10,0x578);
  if (this[0x3900] != (PlayLayer)0x0) {
    (**(code **)(**(long **)(this + 0x38b8) + 0x90))(0xbf800000,*(long **)(this + 0x38b8));
  }
  uVar10 = cocos2d::CCLabelBMFont::create("","chatFont.fnt");
  *(undefined8 *)(this + 0x39d0) = uVar10;
  (**(code **)(*(long *)this + 0x1c0))(this,uVar10,1000);
  plVar20 = *(long **)(this + 0x39d0);
  pcVar22 = *(code **)(*plVar20 + 0x118);
  cocos2d::CCPoint::CCPoint((CCPoint *)&local_18,0.0,1.0);
  (*pcVar22)(plVar20,(CCPoint *)&local_18);
  plVar20 = *(long **)(this + 0x39d0);
  pcVar22 = *(code **)(*plVar20 + 0xb8);
  cocos2d::CCPoint::CCPoint((CCPoint *)&local_28,0.0,0.0);
  cocos2d::CCPoint::CCPoint(&local_20,5.0,local_34 - 10.0);
  cocos2d::CCPoint::operator+((CCPoint *)&local_28,&local_20);
  (*pcVar22)(plVar20,(CCPoint *)&local_18);
  (**(code **)(**(long **)(this + 0x39d0) + 0x3f0))(*(long **)(this + 0x39d0),0xffffff96);
  (**(code **)(**(long **)(this + 0x39d0) + 0xa0))(0x3f000000,*(long **)(this + 0x39d0));
  updateInfoLabel(this);
  (**(code **)(*(long *)this + 0x5f8))(this);
  if ((((*(char *)(*(long *)(this + 0xe08) + 0x154) == '\0') || (this[0x3290] != (PlayLayer)0x0)) ||
      (*(int *)(*(long *)(this + 0x8a0) + 0x364) == 2)) || (this[0x310e] != (PlayLayer)0x0)) {
    fVar23 = 1.0;
  }
  else {
    fVar23 = 2.0;
    (**(code **)(**(long **)(this + 0x38b8) + 0x148))(*(long **)(this + 0x38b8),0);
    pCVar14 = (CCFiniteTimeAction *)cocos2d::CCDelayTime::create(0.5);
    uVar10 = cocos2d::CCCallFunc::create
                       ((CCCallFunc *)this,(CCObject *)PTR_showTwoPlayerGuide_0132c1d8,
                        (_func_void *)0x0);
    pCVar15 = (CCAction *)cocos2d::CCSequence::create(pCVar14,uVar10,0);
    cocos2d::CCNode::runAction((CCNode *)this,pCVar15);
  }
  this[0x3291] = (PlayLayer)0x1;
  this[0x3292] = (PlayLayer)0x1;
  this[0x3285] = (PlayLayer)0x1;
  GJBaseGameLayer::updateCamera((GJBaseGameLayer *)this,0.0);
  uVar10 = cocos2d::CCSprite::create("slidergroove2.png");
  *(undefined8 *)(this + 0x38d0) = uVar10;
  (**(code **)(*(long *)this + 0x1c0))(this,uVar10,10);
  plVar20 = (long *)cocos2d::CCSprite::create("sliderBar2.png");
  lVar8 = *plVar20;
  *(long **)(this + 0x38d8) = plVar20;
  fVar24 = *(float *)(*(long *)(this + 0x38d0) + 0x1b0);
  local_18 = 1.36332e-41;
  fStack_14 = 1.36332e-41;
  pcVar22 = *(code **)(lVar8 + 0x420);
  local_10 = 1.47094e-41;
  local_c = 0x2901;
  *(undefined4 *)(this + 0x38e4) = 0x41000000;
  *(float *)(this + 0x38e0) = fVar24 - 4.0;
  this_02 = (CCTexture2D *)(*pcVar22)();
  cocos2d::CCTexture2D::setTexParameters(this_02,(_ccTexParams *)&local_18);
  lVar8 = *(long *)(this + 0xdf8);
  uStack_1f = *(undefined1 *)(lVar8 + 0xa5b);
  uStack_1e = *(undefined1 *)(lVar8 + 0xa5c);
  local_20 = *(CCPoint *)(lVar8 + 0xa5a);
  (**(code **)(**(long **)(this + 0x38d8) + 0x3b0))(*(long **)(this + 0x38d8),&local_20);
  (**(code **)(**(long **)(this + 0x38d0) + 0x1c0))
            (*(long **)(this + 0x38d0),*(undefined8 *)(this + 0x38d8),0xffffffff);
  plVar20 = *(long **)(this + 0x38d8);
  pcVar22 = *(code **)(*plVar20 + 0x118);
  cocos2d::CCPoint::CCPoint(&local_20,0.0,0.0);
  (*pcVar22)(plVar20,&local_20);
  plVar20 = *(long **)(this + 0x38d8);
  pcVar22 = *(code **)(*plVar20 + 0xb8);
  cocos2d::CCPoint::CCPoint(&local_20,2.0,4.0);
  (*pcVar22)(plVar20,&local_20);
  plVar20 = *(long **)(this + 0x38d0);
  pcVar22 = *(code **)(*plVar20 + 0xb8);
  cocos2d::CCPoint::CCPoint(&local_20,local_38 * 0.5,local_34 - 8.0);
  (*pcVar22)(plVar20,&local_20);
  plVar20 = (long *)cocos2d::CCLabelBMFont::create("100%","bigFont.fnt");
  lVar8 = *plVar20;
  *(long **)(this + 0x38c0) = plVar20;
  (**(code **)(lVar8 + 0xa0))(0x3f000000);
  (**(code **)(*(long *)this + 0x1c0))(this,*(undefined8 *)(this + 0x38c0),0xf);
  plVar20 = *(long **)(this + 0x38c0);
  pcVar22 = *(code **)(*plVar20 + 0xb8);
  cocos2d::CCPoint::CCPoint(&local_20,DAT_006dd064 + local_38 * 0.5,local_34 - 8.0);
  (*pcVar22)(plVar20,&local_20);
  plVar20 = *(long **)(this + 0x38c0);
  pcVar22 = *(code **)(*plVar20 + 0x118);
  cocos2d::CCPoint::CCPoint(&local_20,0.0,0.5);
  (*pcVar22)(plVar20,&local_20);
  updateProgressbar(this);
  (**(code **)(*(long *)this + 0x5f0))(this);
  if (((this[0x3290] == (PlayLayer)0x0) && (*(char *)(*(long *)(this + 0xe08) + 0x19d) == '\0')) &&
     (*(int *)(*(long *)(this + 0xe08) + 0x1ac) < 1)) {
    (**(code **)(**(long **)(this + 0xdf8) + 0x148))(*(long **)(this + 0xdf8),0);
    (**(code **)(**(long **)(this + 0xe00) + 0x148))(*(long **)(this + 0xe00),0);
    loadDefaultColors(this);
    GJBaseGameLayer::updateLevelColors((GJBaseGameLayer *)this);
    lVar8 = *(long *)(this + 0x31e8);
    if (lVar8 == 0) goto LAB_006dcd0c;
LAB_006dc9c4:
    pLVar16 = *(LevelSettingsObject **)(lVar8 + 0x720);
  }
  else {
    (**(code **)(**(long **)(this + 0xdf8) + 0x148))(*(long **)(this + 0xdf8),1);
    (**(code **)(**(long **)(this + 0xe00) + 0x148))(*(long **)(this + 0xe00),1);
    loadDefaultColors(this);
    GJBaseGameLayer::updateLevelColors((GJBaseGameLayer *)this);
    lVar8 = *(long *)(this + 0x31e8);
    if (lVar8 != 0) goto LAB_006dc9c4;
LAB_006dcd0c:
    pLVar16 = *(LevelSettingsObject **)(this + 0xe08);
  }
  GJBaseGameLayer::setupLevelStart((GJBaseGameLayer *)this,pLVar16);
  this[0x31e0] = (PlayLayer)0x1;
  (**(code **)(*(long *)this + 0x498))(0,this);
  GJBaseGameLayer::updateCamera((GJBaseGameLayer *)this,0.0);
  (**(code **)(*(long *)this + 0x4f8))(this,0);
  pGVar9 = (GameManager *)GameManager::sharedState();
  PVar5 = (PlayLayer)GameManager::getGameVariable(pGVar9,"0072");
  this[0x39c8] = PVar5;
  this_03 = (ObjectToolbox *)ObjectToolbox::sharedState();
  uVar10 = ObjectToolbox::intKeyToFrame(this_03,8);
  FUN_00e153b8(&local_30,uVar10,&local_20);
                    /* try { // try from 006dca44 to 006dca67 has its CatchHandler @ 006dd058 */
  plVar20 = (long *)GameObject::createWithKey(8);
  lVar8 = *plVar20;
  *(long **)(this + 0x3768) = plVar20;
  (**(code **)(lVar8 + 0x4e0))();
  pGVar21 = *(GameObject **)(this + 0x3768);
  FUN_00e18d28((CCPoint *)&local_28,&local_30);
                    /* try { // try from 006dca70 to 006dca73 has its CatchHandler @ 006dcfc8 */
  GameObject::addColorSprite(pGVar21,(CCPoint *)&local_28);
  if ((undefined *)(local_28 + -0x18) != PTR_DAT_0132efe8) {
    if (PTR_pthread_create_0132c8e8 == (undefined *)0x0) {
      iVar7 = *(int *)(local_28 + -8);
      *(int *)(local_28 + -8) = iVar7 + -1;
    }
    else {
      piVar18 = (int *)(local_28 + -8);
      do {
        iVar7 = *piVar18;
        cVar6 = '\x01';
        bVar4 = (bool)ExclusiveMonitorPass(piVar18,0x10);
        if (bVar4) {
          *piVar18 = iVar7 + -1;
          cVar6 = ExclusiveMonitorsStatus();
        }
      } while (cVar6 != '\0');
    }
    if (iVar7 < 1) {
      operator_delete((undefined *)(local_28 + -0x18));
    }
  }
  plVar20 = *(long **)(this + 0x3768);
  pcVar22 = *(code **)(*plVar20 + 0x4e8);
                    /* try { // try from 006dca9c to 006dca9f has its CatchHandler @ 006dd058 */
  FUN_00e18d28(&local_20,&local_30);
                    /* try { // try from 006dcaa8 to 006dcaab has its CatchHandler @ 006dd008 */
  (*pcVar22)(plVar20,&local_20);
  lVar8 = CONCAT53(uStack_1d,CONCAT12(uStack_1e,CONCAT11(uStack_1f,local_20)));
  if ((undefined *)(lVar8 + -0x18) != PTR_DAT_0132efe8) {
    if (PTR_pthread_create_0132c8e8 == (undefined *)0x0) {
      iVar7 = *(int *)(lVar8 + -8);
      *(int *)(lVar8 + -8) = iVar7 + -1;
    }
    else {
      piVar18 = (int *)(lVar8 + -8);
      do {
        iVar7 = *piVar18;
        cVar6 = '\x01';
        bVar4 = (bool)ExclusiveMonitorPass(piVar18,0x10);
        if (bVar4) {
          *piVar18 = iVar7 + -1;
          cVar6 = ExclusiveMonitorsStatus();
        }
      } while (cVar6 != '\0');
    }
    if (iVar7 < 1) {
      operator_delete((undefined *)(lVar8 + -0x18));
    }
  }
  plVar20 = *(long **)(this + 0x3768);
  pcVar22 = *(code **)(*plVar20 + 0x548);
                    /* try { // try from 006dcadc to 006dcc37 has its CatchHandler @ 006dd058 */
  pCVar13 = (CCPoint *)(**(code **)(**(long **)(this + 0xdf8) + 0xc0))(*(long **)(this + 0xdf8));
  cocos2d::CCPoint::CCPoint(&local_20,pCVar13);
  (*pcVar22)(plVar20,&local_20);
  pGVar21 = *(GameObject **)(this + 0x3768);
  pGVar21[0x22f] = (GameObject)0x1;
  addObject(this,pGVar21);
  GJBaseGameLayer::createPlayerCollisionBlock((GJBaseGameLayer *)this);
  plVar20 = *(long **)(this + 0x38b8);
  pcVar22 = *(code **)(*plVar20 + 0xb8);
  cocos2d::CCPoint::CCPoint
            (&local_20,*(float *)(this + 0x400) + local_38 * 0.5,
             *(float *)(this + 0x404) + local_34 * 0.5 + DAT_006dd068);
  (*pcVar22)(plVar20,&local_20);
  if (this[0x3290] != (PlayLayer)0x0) {
    (**(code **)(**(long **)(this + 0x38b8) + 0x3f0))(*(long **)(this + 0x38b8),0x32);
  }
  this[0x3291] = (PlayLayer)0x1;
  (**(code **)(*(long *)this + 0x618))(this);
  this[0x32b8] = (PlayLayer)0x0;
  prepareMusic(this,false);
  if (this[0x37c8] == (PlayLayer)0x0) {
                    /* try { // try from 006dcc98 to 006dccb3 has its CatchHandler @ 006dd058 */
    pCVar14 = (CCFiniteTimeAction *)cocos2d::CCDelayTime::create(fVar23);
    uVar10 = cocos2d::CCCallFunc::create
                       ((CCCallFunc *)this,(CCObject *)PTR_onQuit_0132cb10,(_func_void *)0x0);
  }
  else {
    pCVar14 = (CCFiniteTimeAction *)cocos2d::CCDelayTime::create(fVar23);
    uVar10 = cocos2d::CCCallFunc::create
                       ((CCCallFunc *)this,(CCObject *)PTR_startGame_0132c818,(_func_void *)0x0);
  }
  pCVar15 = (CCAction *)cocos2d::CCSequence::create(pCVar14,uVar10,0);
  cocos2d::CCNode::runAction((CCNode *)this,pCVar15);
  cocos2d::CCNode::scheduleUpdate((CCNode *)this);
  GJBaseGameLayer::checkSpawnObjects((GJBaseGameLayer *)this);
  GJEffectManager::updateEffects(*(GJEffectManager **)(this + 0x9a8),0.0);
  (**(code **)(*(long *)this + 0x498))(0,this);
  GJBaseGameLayer::updateLevelColors((GJBaseGameLayer *)this);
  GJBaseGameLayer::updateProximityVolumeEffects((GJBaseGameLayer *)this);
  updateTestModeLabel(this);
  cVar6 = GJBaseGameLayer::shouldExitHackedLevel((GJBaseGameLayer *)this);
  if (cVar6 == '\0') {
    puVar19 = (undefined *)(local_30 + -0x18);
    if (puVar19 == PTR_DAT_0132efe8) goto LAB_006dcc54;
  }
  else {
                    /* try { // try from 006dcda8 to 006dcdb3 has its CatchHandler @ 006dd058 */
    removeAllObjects(this);
    onQuit(this);
    puVar19 = (undefined *)(local_30 + -0x18);
    if (puVar19 == PTR_DAT_0132efe8) goto LAB_006dcc54;
  }
  if (PTR_pthread_create_0132c8e8 == (undefined *)0x0) {
    iVar7 = *(int *)(local_30 + -8);
    *(int *)(local_30 + -8) = iVar7 + -1;
  }
  else {
    piVar18 = (int *)(local_30 + -8);
    do {
      iVar7 = *piVar18;
      cVar6 = '\x01';
      bVar4 = (bool)ExclusiveMonitorPass(piVar18,0x10);
      if (bVar4) {
        *piVar18 = iVar7 + -1;
        cVar6 = ExclusiveMonitorsStatus();
      }
    } while (cVar6 != '\0');
  }
  if (iVar7 < 1) {
    operator_delete(puVar19);
  }
LAB_006dcc54:
  if (local_8 != *(long *)PTR___stack_chk_guard_0132a970) {
                    /* WARNING: Subroutine does not return */
    __stack_chk_fail();
  }
  return;
}


/* END FUNCTION 006dc284 */

/* SOURCE: Dropbox extraction part-00027.c */
/* ===== 006dd06c processCreateObjectsFromSetup ===== */
/* ABI signature: undefined __thiscall processCreateObjectsFromSetup(PlayLayer * this) */

/* WARNING: Restarted to delay deadcode elimination for space: stack */
/* PlayLayer::processCreateObjectsFromSetup() */

void __thiscall PlayLayer::processCreateObjectsFromSetup(PlayLayer *this)

{
  undefined8 *puVar1;
  uint uVar2;
  bool bVar3;
  bool bVar4;
  bool bVar5;
  bool bVar6;
  undefined *puVar7;
  char *pcVar8;
  char cVar9;
  int iVar10;
  int iVar11;
  int iVar12;
  int iVar13;
  uint uVar14;
  uint uVar15;
  long *plVar16;
  long *plVar17;
  void *__dest;
  ulong uVar18;
  ParticleGameObject *this_00;
  CCObject *this_01;
  int iVar19;
  long *plVar20;
  undefined8 *puVar22;
  undefined8 *puVar21;
  int *piVar23;
  CCDictionary *this_02;
  long lVar24;
  long *plVar25;
  size_t __n;
  ulong uVar26;
  undefined4 uVar27;
  ulong uVar28;
  ulong uVar29;
  float fVar30;
  float fVar31;
  ulong local_80;
  long local_78;
  char *local_50;
  long local_48;
  long local_40;
  long *local_38;
  long *local_30;
  long *local_28;
  void *local_20;
  undefined8 *local_18;
  long local_10;
  long local_8;
  
  local_8 = *(long *)PTR___stack_chk_guard_0132a970;
  local_38 = (long *)0x0;
  local_30 = (long *)0x0;
  local_28 = (long *)0x0;
                    /* try { // try from 006dd0ac to 006dd0af has its CatchHandler @ 006dd404 */
  plVar16 = operator_new(0x12c8);
  plVar25 = local_30;
  plVar17 = plVar16;
  if (local_38 != local_30) {
    plVar17 = local_38;
    plVar20 = plVar16;
    do {
      if (plVar20 != (long *)0x0) {
        *plVar20 = *plVar17;
        *plVar17 = (long)(PTR_DAT_0132efe8 + 0x18);
      }
      plVar17 = plVar17 + 1;
      plVar20 = plVar20 + 1;
    } while (local_30 != plVar17);
    plVar17 = (long *)((long)plVar16 +
                      ((long)local_30 - (long)(local_38 + 1) & 0xfffffffffffffff8U) + 8);
  }
  plVar20 = plVar17 + 0x259;
  do {
    if (plVar17 != (long *)0x0) {
      *plVar17 = (long)(PTR_DAT_0132efe8 + 0x18);
    }
    plVar17 = plVar17 + 1;
  } while (plVar17 != plVar20);
  plVar17 = local_38;
  if (local_38 != local_30) {
    do {
      while( true ) {
        lVar24 = *plVar17;
        if ((undefined *)(lVar24 + -0x18) != PTR_DAT_0132efe8) break;
LAB_006dd14c:
        plVar17 = plVar17 + 1;
        if (plVar25 == plVar17) goto LAB_006dd1a4;
      }
      piVar23 = (int *)(lVar24 + -8);
      if (PTR_pthread_create_0132c8e8 == (undefined *)0x0) {
        iVar19 = *(int *)(lVar24 + -8);
        *(int *)(lVar24 + -8) = iVar19 + -1;
      }
      else {
        do {
          iVar19 = *piVar23;
          cVar9 = '\x01';
          bVar3 = (bool)ExclusiveMonitorPass(piVar23,0x10);
          if (bVar3) {
            *piVar23 = iVar19 + -1;
            cVar9 = ExclusiveMonitorsStatus();
          }
        } while (cVar9 != '\0');
      }
      if (0 < iVar19) goto LAB_006dd14c;
      plVar17 = plVar17 + 1;
      operator_delete((undefined *)(lVar24 + -0x18));
    } while (plVar25 != plVar17);
LAB_006dd1a4:
    plVar25 = local_38;
  }
  if (plVar25 != (long *)0x0) {
    operator_delete(plVar25);
  }
  local_28 = plVar16 + 0x259;
  local_20 = (void *)0x0;
  local_18 = (undefined8 *)0x0;
  local_10 = 0;
  local_38 = plVar16;
  local_30 = plVar20;
                    /* try { // try from 006dd1d8 to 006dd1db has its CatchHandler @ 006ddae0 */
  __dest = operator_new(0x12c8);
  __n = (long)local_18 - (long)local_20;
  if ((long)__n >> 3 != 0) {
    memmove(__dest,local_20,__n);
  }
  puVar1 = (undefined8 *)((long)__dest + __n);
  puVar21 = puVar1;
  do {
    puVar22 = puVar21 + 2;
    puVar21[1] = 0;
    *puVar21 = 0;
    puVar21 = puVar22;
  } while (puVar22 != puVar1 + 600);
  puVar1[600] = 0;
  puVar1 = puVar1 + 0x259;
  if (local_20 != (void *)0x0) {
    operator_delete(local_20);
  }
  local_10 = (long)__dest + 0x12c8;
  lVar24 = *(long *)(this + 0x37a8);
  uVar28 = *(long *)(this + 0x37b0) - lVar24 >> 3;
  iVar19 = *(int *)(*(long *)(this + 0x8a0) + 0x364);
  bVar3 = *(bool *)(*(long *)(this + 0x8a0) + 0x1fd);
  fVar30 = (float)(int)(float)(uVar28 / 1000) + 10.0;
  if (DAT_006ddb0c < fVar30) {
    fVar30 = DAT_006ddb0c;
  }
  fVar31 = (float)uVar28;
  iVar11 = *(int *)(this + 0x37cc);
  local_80 = (ulong)iVar11;
  iVar10 = (int)(fVar31 / fVar30);
  local_20 = __dest;
  local_18 = puVar1;
  if (local_80 < uVar28) {
    iVar12 = iVar10 + iVar11;
    if (iVar11 < iVar12) {
      iVar11 = 0;
      local_78 = local_80 << 3;
      do {
        plVar17 = (long *)(lVar24 + local_78);
        lVar24 = 0;
        do {
          *(undefined8 *)((long)local_20 + lVar24) = 0;
          lVar24 = lVar24 + 8;
        } while (lVar24 != 0x12c8);
        uVar18 = FUN_00e16674(plVar17,0x2c,0);
        if (uVar18 != 0xffffffffffffffff) {
          uVar26 = (ulong)(int)*(undefined8 *)(*plVar17 + -0x18);
          bVar6 = false;
          bVar5 = true;
          uVar29 = 0;
LAB_006dd380:
          if (uVar29 != uVar26) {
            if (bVar5) {
              if (*(ulong *)(*plVar17 + -0x18) < uVar29) {
                    /* WARNING: Subroutine does not return */
                    /* try { // try from 006dd9c0 to 006dd9c3 has its CatchHandler @ 006dd9c4 */
                FUN_00e13c5c("%s: __pos (which is %zu) > this->size() (which is %zu)",
                             "basic_string::substr",uVar29,*(ulong *)(*plVar17 + -0x18));
              }
                    /* try { // try from 006dd3ac to 006dd3af has its CatchHandler @ 006dda54 */
              FUN_00e14f84(&local_50,plVar17,uVar29,uVar18 - uVar29);
              pcVar8 = local_50;
              iVar11 = atoi(local_50);
              if (pcVar8 + -0x18 != PTR_DAT_0132efe8) {
                if (PTR_pthread_create_0132c8e8 == (undefined *)0x0) {
                  iVar12 = *(int *)(pcVar8 + -8);
                  *(int *)(pcVar8 + -8) = iVar12 + -1;
                }
                else {
                  piVar23 = (int *)(pcVar8 + -8);
                  do {
                    iVar12 = *piVar23;
                    cVar9 = '\x01';
                    bVar4 = (bool)ExclusiveMonitorPass(piVar23,0x10);
                    if (bVar4) {
                      *piVar23 = iVar12 + -1;
                      cVar9 = ExclusiveMonitorsStatus();
                    }
                  } while (cVar9 != '\0');
                }
                if (iVar12 < 1) {
                  bVar5 = (bool)(bVar5 ^ 1);
                  operator_delete(pcVar8 + -0x18);
                  goto LAB_006dd3d4;
                }
              }
            }
            else if (iVar11 - 1U < 600) {
              plVar25 = local_38 + iVar11;
              if (*(ulong *)(*plVar17 + -0x18) < uVar29) {
                    /* WARNING: Subroutine does not return */
                    /* try { // try from 006dda74 to 006dda77 has its CatchHandler @ 006ddaf4 */
                FUN_00e13c5c("%s: __pos (which is %zu) > this->size() (which is %zu)",
                             "basic_string::substr",uVar29,*(ulong *)(*plVar17 + -0x18));
              }
                    /* try { // try from 006dd4a0 to 006dd4a3 has its CatchHandler @ 006dda58 */
              FUN_00e14f84(&local_48,plVar17,uVar29,uVar18 - uVar29);
                    /* try { // try from 006dd4ac to 006dd4af has its CatchHandler @ 006dda10 */
              FUN_00e163d4(plVar25,&local_48);
              if ((undefined *)(local_48 + -0x18) != PTR_DAT_0132efe8) {
                if (PTR_pthread_create_0132c8e8 == (undefined *)0x0) {
                  iVar12 = *(int *)(local_48 + -8);
                  *(int *)(local_48 + -8) = iVar12 + -1;
                }
                else {
                  piVar23 = (int *)(local_48 + -8);
                  do {
                    iVar12 = *piVar23;
                    cVar9 = '\x01';
                    bVar4 = (bool)ExclusiveMonitorPass(piVar23,0x10);
                    if (bVar4) {
                      *piVar23 = iVar12 + -1;
                      cVar9 = ExclusiveMonitorsStatus();
                    }
                  } while (cVar9 != '\0');
                }
                if (iVar12 < 1) {
                  operator_delete((undefined *)(local_48 + -0x18));
                }
              }
              bVar5 = (bool)(bVar5 ^ 1);
              *(PlayLayer **)((long)local_20 + (long)iVar11 * 8) = this;
              goto LAB_006dd3d4;
            }
            bVar5 = (bool)(bVar5 ^ 1);
          }
LAB_006dd3d4:
          if (!bVar6) {
            uVar29 = uVar18 + 1;
            uVar18 = FUN_00e16674(plVar17,0x2c,uVar29);
            if (uVar18 == 0xffffffffffffffff) {
              bVar6 = true;
              uVar18 = uVar26;
            }
            goto LAB_006dd380;
          }
        }
                    /* try { // try from 006dd4ec to 006dd4ef has its CatchHandler @ 006dda50 */
        this_00 = (ParticleGameObject *)
                  GameObject::objectFromVector
                            ((vector *)&local_38,(vector *)&local_20,(GJBaseGameLayer *)this,bVar3);
        if (this_00 != (ParticleGameObject *)0x0) {
          if (*(int *)(this_00 + 0x3f4) == 0x1f) {
                    /* try { // try from 006dd66c to 006dd66f has its CatchHandler @ 006ddad0 */
            FUN_00e18d28((string *)&local_40,plVar17);
                    /* try { // try from 006dd67c to 006dd67f has its CatchHandler @ 006ddacc */
            StartPosObject::loadSettingsFromString((StartPosObject *)this_00,(string *)&local_40);
            if ((undefined *)(local_40 + -0x18) != PTR_DAT_0132efe8) {
              piVar23 = (int *)(local_40 + -8);
              if (PTR_pthread_create_0132c8e8 == (undefined *)0x0) {
                iVar12 = *(int *)(local_40 + -8);
                *(int *)(local_40 + -8) = iVar12 + -1;
              }
              else {
                do {
                  iVar12 = *piVar23;
                  cVar9 = '\x01';
                  bVar5 = (bool)ExclusiveMonitorPass(piVar23,0x10);
                  if (bVar5) {
                    *piVar23 = iVar12 + -1;
                    cVar9 = ExclusiveMonitorsStatus();
                  }
                } while (cVar9 != '\0');
              }
              if (iVar12 < 1) {
                operator_delete((undefined *)(local_40 + -0x18));
              }
            }
          }
          else if (*(int *)(this_00 + 0x3f4) == 0x811) {
                    /* try { // try from 006dd700 to 006dd703 has its CatchHandler @ 006ddab4 */
            ParticleGameObject::updateParticleStruct(this_00);
          }
                    /* try { // try from 006dd518 to 006dd51b has its CatchHandler @ 006ddab0 */
          iVar12 = (**(code **)(*(long *)this_00 + 0x6f8))(this_00);
          if ((iVar12 != 0x16) || (iVar19 == 1)) {
            iVar12 = *(int *)(this_00 + 0x518);
            if (iVar12 < 1) {
                    /* try { // try from 006dd70c to 006dd70f has its CatchHandler @ 006ddaec */
              cVar9 = GameObject::hasSecondaryColor((GameObject *)this_00);
              uVar14 = 0;
              uVar15 = 2;
              if (cVar9 == '\0') {
                uVar15 = 1;
              }
              do {
                uVar2 = (uVar14 ^ 1) & 1;
                    /* try { // try from 006dd740 to 006dd743 has its CatchHandler @ 006ddaf0 */
                GameObject::getColorKey(SUB81(this_00,0),SUB41(uVar2,0));
                    /* try { // try from 006dd750 to 006dd803 has its CatchHandler @ 006dda78 */
                lVar24 = cocos2d::CCDictionary::objectForKey
                                   (*(CCDictionary **)(this + 0x39e8),(string *)&local_40);
                if (lVar24 == 0) {
                  uVar27 = *(undefined4 *)(this + 0x3a38);
                  this_02 = *(CCDictionary **)(this + 0x39e8);
                  this_01 = operator_new(0x40);
                    /* try { // try from 006dd808 to 006dd80b has its CatchHandler @ 006ddaa0 */
                  cocos2d::CCObject::CCObject(this_01);
                  puVar7 = PTR_vtable_01329cf0;
                  *(undefined4 *)(this_01 + 0x38) = uVar27;
                  *(undefined **)this_01 = puVar7 + 0x10;
                    /* try { // try from 006dd828 to 006dd83b has its CatchHandler @ 006dda78 */
                  cocos2d::CCObject::autorelease(this_01);
                  cocos2d::CCDictionary::setObject(this_02,this_01,(string *)&local_40);
                  *(int *)(this + 0x3a38) = *(int *)(this + 0x3a38) + 1;
                }
                else {
                  lVar24 = cocos2d::CCDictionary::objectForKey
                                     (*(CCDictionary **)(this + 0x39e8),(string *)&local_40);
                  uVar27 = *(undefined4 *)(lVar24 + 0x38);
                }
                if (uVar2 == 0) {
                  *(undefined4 *)(this_00 + 0x51c) = uVar27;
                  if ((undefined *)(local_40 + -0x18) != PTR_DAT_0132efe8) goto LAB_006dd7b8;
                }
                else {
                  *(undefined4 *)(this_00 + 0x518) = uVar27;
                  if ((undefined *)(local_40 + -0x18) != PTR_DAT_0132efe8) {
LAB_006dd7b8:
                    if (PTR_pthread_create_0132c8e8 == (undefined *)0x0) {
                      iVar12 = *(int *)(local_40 + -8);
                      *(int *)(local_40 + -8) = iVar12 + -1;
                    }
                    else {
                      piVar23 = (int *)(local_40 + -8);
                      do {
                        iVar12 = *piVar23;
                        cVar9 = '\x01';
                        bVar5 = (bool)ExclusiveMonitorPass(piVar23,0x10);
                        if (bVar5) {
                          *piVar23 = iVar12 + -1;
                          cVar9 = ExclusiveMonitorsStatus();
                        }
                      } while (cVar9 != '\0');
                    }
                    if (iVar12 < 1) {
                      operator_delete((void *)(local_40 + -0x18));
                    }
                  }
                }
                uVar14 = uVar14 + 1;
              } while (uVar14 != uVar15);
            }
            else {
              iVar13 = *(int *)(this + 0x3a38);
              if (*(int *)(this + 0x3a38) < iVar12) {
                *(int *)(this + 0x3a38) = iVar12;
                iVar13 = iVar12;
              }
              if (iVar13 < *(int *)(this_00 + 0x51c)) {
                *(int *)(this + 0x3a38) = *(int *)(this_00 + 0x51c);
              }
            }
                    /* try { // try from 006dd628 to 006dd62b has its CatchHandler @ 006ddab8 */
            iVar12 = (**(code **)(*(long *)this_00 + 0x6f8))(this_00);
            if (iVar12 == 0x1f) {
                    /* try { // try from 006dd6d4 to 006dd6d7 has its CatchHandler @ 006dda4c */
              uVar14 = cocos2d::CCArray::count(*(CCArray **)(this + 0x37c0));
              if (uVar14 < 3) {
                    /* try { // try from 006dd6ec to 006dd6ef has its CatchHandler @ 006dda48 */
                cocos2d::CCArray::addObject(*(CCArray **)(this + 0x37c0),(CCObject *)this_00);
                    /* try { // try from 006dd6f8 to 006dd6fb has its CatchHandler @ 006ddaf8 */
                addObject(this,(GameObject *)this_00);
              }
            }
            else {
                    /* try { // try from 006dd63c to 006dd63f has its CatchHandler @ 006dda44 */
              addObject(this,(GameObject *)this_00);
            }
          }
        }
                    /* try { // try from 006dd544 to 006dd547 has its CatchHandler @ 006dda40 */
        FUN_00e174b8(plVar17,0,*(undefined8 *)(*plVar17 + -0x18),0);
        iVar13 = (int)local_80;
        if (local_80 == uVar28 - 1) {
          uVar28 = *(long *)(this + 0x37b0) - *(long *)(this + 0x37a8) >> 3;
          iVar12 = iVar10 + *(int *)(this + 0x37cc);
          fVar31 = (float)uVar28;
          break;
        }
        local_80 = local_80 + 1;
        local_78 = local_78 + 8;
        iVar12 = iVar10 + *(int *)(this + 0x37cc);
        if (iVar12 <= iVar13 + 1) goto LAB_006dd964;
        lVar24 = *(long *)(this + 0x37a8);
      } while( true );
    }
  }
  else {
    iVar12 = iVar10 + iVar11;
  }
LAB_006dd868:
  *(int *)(this + 0x37cc) = iVar12;
  fVar31 = (float)(iVar12 + -1) / fVar31;
  if (1.0 < fVar31) {
    fVar31 = 1.0;
  }
  *(float *)(this + 0x3254) = fVar31;
  if (uVar28 <= (ulong)(long)iVar12) {
                    /* try { // try from 006dd9e0 to 006dd9e3 has its CatchHandler @ 006dda3c */
    createObjectsFromSetupFinished(this);
    *(undefined4 *)(this + 0x3254) = 0x3f800000;
                    /* try { // try from 006dd9f4 to 006dd9f7 has its CatchHandler @ 006dda38 */
    setupHasCompleted(this);
  }
  if (local_20 != (void *)0x0) {
    operator_delete(local_20);
  }
  plVar25 = local_30;
  plVar17 = local_38;
  if (local_38 != local_30) {
    do {
      while( true ) {
        lVar24 = *plVar17;
        if ((undefined *)(lVar24 + -0x18) != PTR_DAT_0132efe8) break;
LAB_006dd8c8:
        plVar17 = plVar17 + 1;
        if (plVar25 == plVar17) goto LAB_006dd920;
      }
      piVar23 = (int *)(lVar24 + -8);
      if (PTR_pthread_create_0132c8e8 == (undefined *)0x0) {
        iVar19 = *(int *)(lVar24 + -8);
        *(int *)(lVar24 + -8) = iVar19 + -1;
      }
      else {
        do {
          iVar19 = *piVar23;
          cVar9 = '\x01';
          bVar3 = (bool)ExclusiveMonitorPass(piVar23,0x10);
          if (bVar3) {
            *piVar23 = iVar19 + -1;
            cVar9 = ExclusiveMonitorsStatus();
          }
        } while (cVar9 != '\0');
      }
      if (0 < iVar19) goto LAB_006dd8c8;
      plVar17 = plVar17 + 1;
      operator_delete((undefined *)(lVar24 + -0x18));
    } while (plVar25 != plVar17);
LAB_006dd920:
    plVar25 = local_38;
  }
  if (plVar25 != (long *)0x0) {
    operator_delete(plVar25);
  }
  if (local_8 != *(long *)PTR___stack_chk_guard_0132a970) {
                    /* WARNING: Subroutine does not return */
    __stack_chk_fail();
  }
  return;
LAB_006dd964:
  uVar28 = *(long *)(this + 0x37b0) - *(long *)(this + 0x37a8) >> 3;
  fVar31 = (float)uVar28;
  goto LAB_006dd868;
}


/* END FUNCTION 006dd06c */

/* SOURCE: Dropbox extraction part-00027.c */
/* ===== 006e45e8 startGame ===== */
/* ABI signature: undefined __thiscall startGame(PlayLayer * this) */

/* PlayLayer::startGame() */

void __thiscall PlayLayer::startGame(PlayLayer *this)

{
  long lVar1;
  
  lVar1 = cocos2d::CCDirector::sharedDirector();
  *(undefined1 *)(lVar1 + 0xaa) = 1;
  this[0x32b8] = (PlayLayer)0x1;
  (**(code **)(**(long **)(this + 0xdf8) + 0x148))(*(long **)(this + 0xdf8),1);
  (**(code **)(**(long **)(this + 0xe00) + 0x148))(*(long **)(this + 0xe00),1);
  startMusic(this);
  return;
}


/* END FUNCTION 006e45e8 */

/* SOURCE: Dropbox extraction part-00027.c */
/* ===== 006e5158 resetLevel ===== */
/* ABI signature: undefined __thiscall resetLevel(PlayLayer * this) */

/* PlayLayer::resetLevel() */

void __thiscall PlayLayer::resetLevel(PlayLayer *this)

{
  undefined8 *puVar1;
  PlayLayer PVar2;
  PlayLayer PVar3;
  bool bVar4;
  float fVar5;
  double dVar6;
  undefined *puVar7;
  float fVar8;
  float fVar9;
  bool bVar10;
  char cVar11;
  int iVar12;
  uint uVar13;
  clock_t cVar14;
  ulong uVar15;
  GameObject *pGVar16;
  CCPoint *pCVar17;
  GameStatsManager *this_00;
  FMODAudioEngine *pFVar18;
  CCFiniteTimeAction *pCVar19;
  undefined8 uVar20;
  CCAction *pCVar21;
  int iVar22;
  long *plVar23;
  uint *puVar24;
  LevelSettingsObject *pLVar25;
  long lVar26;
  code *pcVar27;
  long lVar28;
  int *piVar29;
  undefined8 *puVar30;
  uint uVar31;
  long lVar32;
  double dVar33;
  float local_30;
  float local_2c;
  float local_28 [2];
  undefined1 local_20 [8];
  long local_18;
  undefined8 local_10;
  long local_8;
  
  PVar2 = this[0x3291];
  local_8 = *(long *)PTR___stack_chk_guard_0132a970;
  if ((PVar2 == (PlayLayer)0x0) &&
     ((this[0x310e] != (PlayLayer)0x0 || (this[0x3250] != (PlayLayer)0x0)))) {
LAB_006e5858:
    pFVar18 = (FMODAudioEngine *)FMODAudioEngine::sharedEngine();
    FMODAudioEngine::stopAllEffects(pFVar18);
    if ((this[0x3250] == (PlayLayer)0x0) || (this[0x3251] != (PlayLayer)0x0)) {
      if (this[0x310e] == (PlayLayer)0x0) {
        GJBaseGameLayer::pauseAudio();
      }
      else {
        pFVar18 = (FMODAudioEngine *)FMODAudioEngine::sharedEngine();
        FMODAudioEngine::pauseAllMusic(pFVar18,false);
      }
    }
  }
  else {
    if (this[0x3836] == (PlayLayer)0x0) {
      PVar3 = this[0x8ae];
LAB_006e5850:
      this[0x3836] = PVar3;
    }
    else {
      PVar3 = this[0x8ae];
      if (PVar3 != (PlayLayer)0x0) goto LAB_006e5850;
      this[0x3836] = (PlayLayer)0x0;
      toggleIgnoreDamage(this,false);
      PVar2 = this[0x3291];
    }
    if (PVar2 == (PlayLayer)0x0) goto LAB_006e5858;
  }
  GJBaseGameLayer::preResumeGame((GJBaseGameLayer *)this);
  cVar14 = clock();
  *(clock_t *)PTR_dwTickStartp_0132bb50 = cVar14;
  GJBaseGameLayer::resetLevelVariables((GJBaseGameLayer *)this);
  if ((this[0x3762] != (PlayLayer)0x0) && (cVar11 = shouldDebugDraw(this), cVar11 == '\0')) {
    toggleDebugDraw(this);
  }
  *(undefined4 *)(this + 0x3d0) = 0;
  *(undefined4 *)(this + 0x3d8) = 0;
  *(undefined4 *)(this + 0x3344) = 0;
  this[0x31e1] = (PlayLayer)0x1;
  *(undefined8 *)(this + 0x3a40) = 0;
  this[0x3a3c] = (PlayLayer)0x0;
  *(undefined4 *)(this + 0x3340) = 0;
  *(undefined4 *)(this + 0x3320) = 0;
  if ((this[0x31f0] == (PlayLayer)0x0) || (uVar15 = *(ulong *)(this + 0x3338), uVar15 == 0)) {
    gettimeofday((timeval *)local_20,(__timezone_ptr_t)0x0);
    uVar15 = local_18 * (long)local_20;
    *(ulong *)(this + 0x3328) = uVar15;
  }
  else {
    *(ulong *)(this + 0x3328) = uVar15;
  }
  GameToolbox::fast_srand(uVar15);
  *(undefined4 *)(this + 0x32f8) = 0;
  this[0x379e] = (PlayLayer)0x0;
  *(undefined4 *)(this + 0x3798) = 0;
  UILayer::toggleMenuVisibility(*(UILayer **)(this + 0x3540),true);
  plVar23 = *(long **)(this + 0x3288);
  this[0x3956] = (PlayLayer)0x0;
  this[0x3955] = (PlayLayer)0x0;
  this[0x3570] = (PlayLayer)0x0;
  if (plVar23 != (long *)0x0) {
    lVar26 = *plVar23;
    this[0x3858] = (PlayLayer)0x0;
    *(undefined1 *)(plVar23 + 0xa8) = 0;
    pcVar27 = *(code **)(lVar26 + 0x80);
    *(undefined1 *)((long)plVar23 + 0x541) = 0;
    (*pcVar27)(0x3f800000,plVar23);
    fVar5 = DAT_006e5c50;
    plVar23 = *(long **)(this + 0x3288);
    pcVar27 = *(code **)(*plVar23 + 0x548);
    *(float *)(this + 0x3280) = *(float *)(this + 0x385c);
    cocos2d::CCPoint::CCPoint((CCPoint *)local_20,*(float *)(this + 0x385c),fVar5);
    (*pcVar27)(plVar23,(CCPoint *)local_20);
    GJBaseGameLayer::reorderObjectSection((GJBaseGameLayer *)this,*(GameObject **)(this + 0x3288));
    (**(code **)(**(long **)(this + 0x3288) + 0x510))(*(long **)(this + 0x3288),1);
  }
  this[0x395c] = (PlayLayer)0x0;
  *(undefined4 *)(this + 0x3960) = 0;
  *(undefined4 *)(this + 0x3964) = 0;
  this[0x3968] = (PlayLayer)0x0;
  this[0x394c] = (PlayLayer)0x0;
  FUN_00e1798c(this + 0x3310,&DAT_010288a0,0);
  *(undefined4 *)(this + 0x38ec) = 0;
  *(undefined4 *)(this + 0x39c0) = 0;
  UILayer::enableMenu(*(UILayer **)(this + 0x3540));
  GJBaseGameLayer::resetActiveEnterEffects((GJBaseGameLayer *)this);
  if (*(double *)(this + 0x39a0) < *(double *)(this + 0x3998)) {
    *(double *)(this + 0x39a0) = *(double *)(this + 0x3998);
  }
  *(undefined4 *)(this + 0x30f0) = 0;
  uVar31 = 0;
  pcVar27 = *(code **)(*(long *)this + 0x4f8);
  *(undefined8 *)(this + 0x3998) = 0;
  *(undefined8 *)(this + 0x39b0) = 0;
  *(undefined8 *)(this + 0x39b8) = 0;
  (*pcVar27)(this,0);
  fVar5 = DAT_006e5c60;
  dVar6 = DAT_006e5c58;
  iVar12 = cocos2d::CCArray::count(*(CCArray **)(this + 0xe10));
  if (iVar12 != 0) {
    do {
      pGVar16 = (GameObject *)cocos2d::CCArray::objectAtIndex(*(CCArray **)(this + 0xe10),uVar31);
      (**(code **)(*(long *)pGVar16 + 0x540))(&local_30);
      (**(code **)(*(long *)pGVar16 + 0x4f8))(pGVar16);
      if (-1 < *(int *)(pGVar16 + 0x274)) {
        dVar33 = *(double *)(pGVar16 + 0x3a0);
        if (dVar33 <= 0.0) {
          iVar12 = 0;
LAB_006e53e8:
          dVar33 = *(double *)(pGVar16 + 0x3a8);
          if (0.0 < dVar33) goto LAB_006e53f4;
LAB_006e58ec:
          iVar22 = 0;
        }
        else {
          if (dVar6 <= dVar33) {
            iVar12 = (int)(*(float *)(this + 0x3688) * fVar5);
            goto LAB_006e53e8;
          }
          iVar12 = (int)(dVar33 * (double)*(float *)(this + 0x3688));
          dVar33 = *(double *)(pGVar16 + 0x3a8);
          if (dVar33 <= 0.0) goto LAB_006e58ec;
LAB_006e53f4:
          if (dVar6 <= dVar33) {
            iVar22 = (int)(*(float *)(this + 0x368c) * fVar5);
          }
          else {
            iVar22 = (int)(dVar33 * (double)*(float *)(this + 0x368c));
          }
        }
        if ((iVar12 != *(int *)(pGVar16 + 0x274)) || (iVar22 != *(int *)(pGVar16 + 0x278))) {
          GJBaseGameLayer::reorderObjectSection((GJBaseGameLayer *)this,pGVar16);
          if ((*(int *)(this + 0x3100) < *(int *)(pGVar16 + 0x274)) ||
             (((*(int *)(pGVar16 + 0x274) < *(int *)(this + 0x30fc) ||
               (*(int *)(this + 0x3108) < *(int *)(pGVar16 + 0x278))) ||
              (*(int *)(pGVar16 + 0x278) < *(int *)(this + 0x3104))))) {
            (**(code **)(*(long *)pGVar16 + 0x510))(pGVar16,1);
          }
        }
      }
      fVar8 = local_30;
      (**(code **)(*(long *)pGVar16 + 0x540))(local_28,pGVar16);
      fVar9 = local_2c;
      if (fVar8 == local_28[0]) {
                    /* try { // try from 006e5890 to 006e5893 has its CatchHandler @ 006e5c04 */
        (**(code **)(*(long *)pGVar16 + 0x540))((CCPoint *)local_20,pGVar16);
        if (fVar9 != (float)local_20._4_4_) goto LAB_006e548c;
      }
      else {
LAB_006e548c:
        pGVar16[0x338] = (GameObject)0x1;
        (**(code **)(*(long *)pGVar16 + 0x6e0))(pGVar16,1);
        (**(code **)(*(long *)pGVar16 + 0x6f0))(pGVar16,1);
      }
      uVar31 = uVar31 + 1;
      uVar13 = cocos2d::CCArray::count(*(CCArray **)(this + 0xe10));
    } while (uVar31 < uVar13);
  }
  AudioEffectsLayer::resetAudioVars(*(AudioEffectsLayer **)(this + 0x32d0));
  loadDefaultColors(this);
  lVar26 = loadLastCheckpoint(this);
  if (this[0x31f0] == (PlayLayer)0x0) {
    GJEffectManager::getPersistentStateString();
                    /* try { // try from 006e5508 to 006e550b has its CatchHandler @ 006e5c24 */
    FUN_00e18ea8(this + 0x3440,(CCPoint *)local_20);
    if ((undefined *)((long)local_20 + -0x18) != PTR_DAT_0132efe8) {
      if (PTR_pthread_create_0132c8e8 == (undefined *)0x0) {
        iVar12 = *(int *)((long)local_20 + -8);
        *(int *)((long)local_20 + -8) = iVar12 + -1;
      }
      else {
        piVar29 = (int *)((long)local_20 + -8);
        do {
          iVar12 = *piVar29;
          cVar11 = '\x01';
          bVar10 = (bool)ExclusiveMonitorPass(piVar29,0x10);
          if (bVar10) {
            *piVar29 = iVar12 + -1;
            cVar11 = ExclusiveMonitorsStatus();
          }
        } while (cVar11 != '\0');
      }
      if (iVar12 < 1) {
        operator_delete((undefined *)((long)local_20 + -0x18));
      }
    }
  }
  GJEffectManager::resetUsedItemState(*(GJEffectManager **)(this + 0x9a8));
  if (lVar26 == 0) {
    *(undefined4 *)(this + 0x3568) = 0;
    *(undefined4 *)(this + 0x356c) = 0;
    *(undefined8 *)(this + 0x3560) = 0;
    GJBaseGameLayer::resetRecord((GJBaseGameLayer *)this,0,false);
    *(undefined8 *)(this + 0x3330) = *(undefined8 *)(this + 0x3328);
    if (*(long *)(this + 0x31e8) == 0) {
      pLVar25 = *(LevelSettingsObject **)(this + 0xe08);
    }
    else {
      if (*(CheckpointObject **)(this + 0x3860) != (CheckpointObject *)0x0) {
        loadFromCheckpoint(this,*(CheckpointObject **)(this + 0x3860));
        goto LAB_006e553c;
      }
      pLVar25 = *(LevelSettingsObject **)(*(long *)(this + 0x31e8) + 0x720);
    }
    GJBaseGameLayer::setupLevelStart((GJBaseGameLayer *)this,pLVar25);
  }
  else {
    this[0x32b9] = (PlayLayer)0x0;
    if (this[0x31f0] == (PlayLayer)0x0) {
      GJBaseGameLayer::resetRecord((GJBaseGameLayer *)this,*(int *)(this + 0x3dc),false);
    }
  }
LAB_006e553c:
  plVar23 = *(long **)(this + 0xdf8);
  pCVar17 = (CCPoint *)(**(code **)(*plVar23 + 0xc0))(plVar23);
  cocos2d::CCPoint::CCPoint((CCPoint *)local_20,pCVar17);
  cocos2d::CCPoint::operator=((CCPoint *)(plVar23 + 0x14c),(CCPoint *)local_20);
  if (this[0x412] == (PlayLayer)0x0) {
    (**(code **)(**(long **)(this + 0xe00) + 0xb8))(*(long **)(this + 0xe00),&DAT_01341eb0);
    lVar32 = *(long *)(this + 0xe00);
    cocos2d::CCPoint::CCPoint((CCPoint *)local_20,(CCPoint *)&DAT_01341eb0);
    cocos2d::CCPoint::operator=((CCPoint *)(lVar32 + 0xa60),(CCPoint *)local_20);
  }
  else {
    plVar23 = *(long **)(this + 0xe00);
    pCVar17 = (CCPoint *)(**(code **)(*plVar23 + 0xc0))(plVar23);
    cocos2d::CCPoint::CCPoint((CCPoint *)local_20,pCVar17);
    cocos2d::CCPoint::operator=((CCPoint *)(plVar23 + 0x14c),(CCPoint *)local_20);
  }
  if (lVar26 == 0) {
    pGVar16 = *(GameObject **)(this + 0xdf8);
    pCVar17 = (CCPoint *)(**(code **)(*(long *)pGVar16 + 0xc0))(pGVar16);
    GameObject::setLastPosition(pGVar16,pCVar17);
    pGVar16 = *(GameObject **)(this + 0xe00);
    pCVar17 = (CCPoint *)(**(code **)(*(long *)pGVar16 + 0xc0))(pGVar16);
    GameObject::setLastPosition(pGVar16,pCVar17);
    if ((*(long *)(this + 0x31e8) != 0) && (*(long *)(this + 0x3860) == 0)) {
      GJBaseGameLayer::loadStartPosObject((GJBaseGameLayer *)this);
    }
  }
  GJBaseGameLayer::updatePlayerCollisionBlocks((GJBaseGameLayer *)this);
  if ((this[0x3292] == (PlayLayer)0x0) &&
     (PlayerObject::playSpawnEffect(*(PlayerObject **)(this + 0xdf8)), this[0x412] != (PlayLayer)0x0
     )) {
    PlayerObject::playSpawnEffect(*(PlayerObject **)(this + 0xe00));
  }
  GJBaseGameLayer::stopCameraShake((GJBaseGameLayer *)this);
  if (*(long *)(this + 0x31e8) == 0) {
    if (lVar26 != 0) goto LAB_006e55c4;
    this[0x8b2] = (PlayLayer)0x1;
    GJBaseGameLayer::checkSpawnObjects((GJBaseGameLayer *)this);
LAB_006e5a58:
    GJBaseGameLayer::updateProximityVolumeEffects((GJBaseGameLayer *)this);
    GJBaseGameLayer::updateLevelColors((GJBaseGameLayer *)this);
    GJBaseGameLayer::updateCamera((GJBaseGameLayer *)this,0.0);
    (**(code **)(*(long *)this + 0x498))(0,this);
    GJBaseGameLayer::updateGradientLayers((GJBaseGameLayer *)this);
    GJBaseGameLayer::updateShaderLayer((GJBaseGameLayer *)this,0.0);
    updateAttempts(this);
    *(undefined4 *)(this + 0x3450) = *(undefined4 *)(this + 0x30f4);
    FUN_00e18ea8(this + 0x3448,this + 0x3440);
  }
  else {
    if (lVar26 == 0) goto LAB_006e5a58;
LAB_006e55c4:
    if (0 < *(int *)(lVar26 + 0xe94)) {
      local_20 = (undefined1  [8])0x0;
      local_18 = 0;
      local_10 = 0;
                    /* try { // try from 006e55fc to 006e55ff has its CatchHandler @ 006e5c08 */
      (**(code **)(*(long *)this + 0x4d8))
                (0,this,*(int *)(lVar26 + 0xe94),0,(CCPoint *)local_20,
                 *(undefined4 *)(lVar26 + 0xe90),0);
      if (local_20 != (undefined1  [8])0x0) {
        operator_delete((void *)local_20);
      }
    }
    GJBaseGameLayer::gameEventTriggered((GJBaseGameLayer *)this,0x40,0,0);
    GJBaseGameLayer::updateProximityVolumeEffects((GJBaseGameLayer *)this);
    GJBaseGameLayer::updateLevelColors((GJBaseGameLayer *)this);
    GJBaseGameLayer::updateCamera((GJBaseGameLayer *)this,0.0);
    (**(code **)(*(long *)this + 0x498))(0,this);
    GJBaseGameLayer::updateGradientLayers((GJBaseGameLayer *)this);
    GJBaseGameLayer::updateShaderLayer((GJBaseGameLayer *)this,0.0);
    updateAttempts(this);
  }
  this_00 = (GameStatsManager *)GameStatsManager::sharedState();
  GameStatsManager::incrementStat(this_00,"2");
  lVar32 = *(long *)(this + 0x8a0);
  iVar12 = (*(int *)(lVar32 + 0x218) - *(int *)(lVar32 + 0x21c)) + 1;
  *(int *)(lVar32 + 0x220) = iVar12;
  iVar22 = rand();
  iVar22 = (int)((float)iVar22 * DAT_006e5c64 * DAT_006e5c68);
  *(int *)(lVar32 + 0x21c) = iVar22;
  *(int *)(lVar32 + 0x218) = iVar12 + iVar22;
  updateProgressbar(this);
  GJBaseGameLayer::refreshCounterLabels((GJBaseGameLayer *)this);
  PVar2 = this[0x32b8];
  bVar10 = lVar26 == 0;
  if (this[0x310e] == (PlayLayer)0x0) {
    bVar4 = (bool)(bVar10 & (byte)PVar2);
    if ((bVar4 != false) && (bVar10 = bVar4, *(long *)(this + 0x31e8) == 0)) {
      startMusic(this);
    }
  }
  else {
    this[0x32b8] = (PlayLayer)0x0;
  }
  lVar32 = GameManager::sharedState();
  if (((*(char *)(lVar32 + 0x333) == '\0') || (this[0x3250] != (PlayLayer)0x0)) ||
     (this[0x3290] != (PlayLayer)0x0)) {
    GJBaseGameLayer::removeReleasedButtons((GJBaseGameLayer *)this);
    cVar11 = UILayer::isJumpButtonPressed(*(UILayer **)(this + 0x3540));
    if (cVar11 == '\0') goto LAB_006e593c;
LAB_006e571c:
    GJBaseGameLayer::queueButton((GJBaseGameLayer *)this,1,true,false,0.0);
  }
  else {
    tryStartRecord(this);
    GJBaseGameLayer::removeReleasedButtons((GJBaseGameLayer *)this);
    cVar11 = UILayer::isJumpButtonPressed(*(UILayer **)(this + 0x3540));
    if (cVar11 != '\0') goto LAB_006e571c;
LAB_006e593c:
    GJBaseGameLayer::queueButton((GJBaseGameLayer *)this,1,false,false,0.0);
  }
  if ((this[0x3250] == (PlayLayer)0x0) && (this[0x3836] == (PlayLayer)0x0)) {
    this[0x37a0] = (PlayLayer)0x0;
  }
  this[0x3291] = (PlayLayer)0x0;
  this[0x3285] = (PlayLayer)0x0;
  GJBaseGameLayer::syncBGTextures((GJBaseGameLayer *)this);
  cVar14 = clock();
  puVar7 = PTR_dwDurationp_0132b530;
  lVar28 = *(long *)PTR_dwTickStartp_0132bb50;
  lVar32 = *(long *)(this + 0x1070);
  *(clock_t *)PTR_dwTickEndp_0132ec18 = cVar14;
  *(clock_t *)puVar7 = cVar14 - lVar28;
  if (lVar32 != 0) {
    puVar24 = *(uint **)(lVar32 + 0x38);
    uVar31 = *puVar24;
    if (uVar31 != 0) {
      puVar30 = *(undefined8 **)(puVar24 + 4);
      puVar1 = puVar30 + ((ulong)uVar31 - 1);
      for (; (puVar30 <= puVar1 && ((CCNode *)*puVar30 != (CCNode *)0x0)); puVar30 = puVar30 + 1) {
        cocos2d::CCNode::qsortAllChildrenWithIndex((CCNode *)*puVar30);
      }
    }
  }
  GJBaseGameLayer::sortSectionVector((GJBaseGameLayer *)this);
  if ((this[0x310e] == (PlayLayer)0x0) ||
     ((PVar2 == (PlayLayer)0x0 && (this[0x3834] == (PlayLayer)0x0)))) {
    this[0x8b2] = (PlayLayer)0x0;
    this[0x3746] = (PlayLayer)0x1;
    if (lVar26 == 0) goto LAB_006e5810;
  }
  else {
    this[0x3834] = (PlayLayer)0x0;
    if (bVar10 != false) {
      pCVar19 = (CCFiniteTimeAction *)cocos2d::CCDelayTime::create(DAT_006e5c6c);
      uVar20 = cocos2d::CCCallFunc::create
                         ((CCCallFunc *)this,(CCObject *)PTR_startGameDelayed_0132da28,
                          (_func_void *)0x0);
      pCVar21 = (CCAction *)cocos2d::CCSequence::create(pCVar19,uVar20,0);
      cocos2d::CCNode::runAction((CCNode *)this,pCVar21);
      this[0x8b2] = (PlayLayer)0x0;
      this[0x3746] = (PlayLayer)0x1;
      goto LAB_006e5810;
    }
    this[0x32b8] = (PlayLayer)0x1;
    this[0x8b2] = (PlayLayer)0x0;
    this[0x3746] = (PlayLayer)0x1;
  }
  cocos2d::CCPoint::operator=((CCPoint *)(this + 0x50c),(CCPoint *)(lVar26 + 0x4a4));
  cocos2d::CCPoint::operator=((CCPoint *)(this + 0x4bc),(CCPoint *)(lVar26 + 0x454));
  cocos2d::CCPoint::operator=((CCPoint *)(this + 0x1d0),(CCPoint *)(lVar26 + 0x168));
LAB_006e5810:
  if (local_8 != *(long *)PTR___stack_chk_guard_0132a970) {
                    /* WARNING: Subroutine does not return */
    __stack_chk_fail();
  }
  return;
}


/* END FUNCTION 006e5158 */

/* SOURCE: Dropbox extraction part-00035.c */
/* ===== 0072cfd0 hitGround ===== */
/* ABI signature: undefined __thiscall hitGround(PlayerObject * this, GameObject * param_1, bool param_2) */

/* PlayerObject::hitGround(GameObject*, bool) */

void __thiscall PlayerObject::hitGround(PlayerObject *this,GameObject *param_1,bool param_2)

{
  CCParticleSystem *this_00;
  PlayerObject PVar1;
  undefined4 uVar2;
  bool bVar3;
  char cVar4;
  int iVar5;
  uint uVar6;
  int iVar7;
  CCPoint *pCVar8;
  long lVar9;
  float *pfVar10;
  int *piVar11;
  undefined8 uVar12;
  code *pcVar13;
  float fVar14;
  double dVar15;
  double dVar16;
  float fVar17;
  undefined4 local_18;
  undefined4 local_14;
  long local_10;
  long local_8;
  
  local_8 = *(long *)PTR___stack_chk_guard_0132a970;
  if (param_1 == (GameObject *)0x0) {
    iVar5 = 0;
  }
  else {
    iVar5 = (int)*(short *)(param_1 + 0x3e6);
  }
  dVar16 = *(double *)(this + 0x978);
  *(int *)(this + 0x9c4) = iVar5;
  this[0xaf8] = (PlayerObject)0x0;
  iVar5 = flipMod(this);
  if ((*(long *)(this + 0xc18) != 0) && (this[0x994] == (PlayerObject)0x0)) {
    cVar4 = playerIsFalling(this,-14.0);
    if (cVar4 == '\0') {
      cVar4 = playerIsFalling(this,-8.0);
      if (cVar4 == '\0') {
        cVar4 = playerIsFalling(this,-4.0);
        if (cVar4 == '\0') {
          cVar4 = playerIsFalling(this,-1.0);
          if (cVar4 != '\0') {
            if (this[0x9e4] == (PlayerObject)0x0) {
              gameEventTriggered(this,2,*(int *)(this + 0x9c4));
            }
            else {
              gameEventTriggered(this,1,*(int *)(this + 0x9c4));
            }
          }
        }
        else {
          gameEventTriggered(this,3,*(int *)(this + 0x9c4));
        }
      }
      else {
        gameEventTriggered(this,4,*(int *)(this + 0x9c4));
      }
    }
    else {
      gameEventTriggered(this,5,*(int *)(this + 0x9c4));
    }
    if (*(float *)(this + 0xc34) != 0.0) {
      lVar9 = (**(code **)(*(long *)this + 0xc0))(this);
      fVar14 = ABS(*(float *)(this + 0xc34) - *(float *)(lVar9 + 4));
      if (0.0 < fVar14) {
        if (DAT_0072d658 < fVar14) {
          gameEventTriggered(this,0x44,*(int *)(this + 0x9c4));
        }
        else if (DAT_0072d65c < fVar14) {
          gameEventTriggered(this,0x43,*(int *)(this + 0x9c4));
        }
        else if (DAT_0072d660 < fVar14) {
          gameEventTriggered(this,0x42,*(int *)(this + 0x9c4));
        }
        else if (7.5 < fVar14) {
          gameEventTriggered(this,0x41,*(int *)(this + 0x9c4));
        }
      }
      *(undefined4 *)(this + 0xc34) = 0;
    }
  }
  setYVelocity(0.0,(int)this);
  this[0xae9] = (PlayerObject)0x0;
  if ((((!param_2) && (this[0x9e4] == (PlayerObject)0x0)) &&
      (cVar4 = levelFlipping(this), cVar4 == '\0')) && (this[0x70b] == (PlayerObject)0x0)) {
    PVar1 = this[0x8d8];
    this[0x8d8] = (PlayerObject)((byte)PVar1 ^ 1);
    this_00 = *(CCParticleSystem **)(this + 0x8e8);
    if (PVar1 != (PlayerObject)0x0) {
      this_00 = *(CCParticleSystem **)(this + 0x8e0);
    }
    uVar6 = (**(code **)(*(long *)this_00 + 0x380))(this_00);
    if (uVar6 < 3) {
      fVar14 = *(float *)(this + 0x8f0);
      pcVar13 = *(code **)(*(long *)this_00 + 0x3e0);
      iVar7 = flipMod(this);
      (*pcVar13)(fVar14 * (float)iVar7,this_00);
      pcVar13 = *(code **)(*(long *)this_00 + 0x408);
      pfVar10 = (float *)(**(code **)(**(long **)(this + 0x8e0) + 0x400))(*(long **)(this + 0x8e0));
      fVar17 = *(float *)(this + 0x8f4);
      fVar14 = *pfVar10;
      iVar7 = flipMod(this);
      cocos2d::CCPoint::CCPoint((CCPoint *)&local_10,fVar14,fVar17 * (float)iVar7);
      (*pcVar13)(this_00,(CCPoint *)&local_10);
      iVar7 = flipMod(this);
      cocos2d::CCPoint::CCPoint
                ((CCPoint *)&local_18,0.0,(float)(iVar7 * -0xf) * *(float *)(this + 0x9c8));
      uVar2 = local_18;
      if (this[0x99b] == (PlayerObject)0x0) {
        (**(code **)(*(long *)this_00 + 0x158))(0,this_00);
      }
      else {
        local_18 = local_14;
        local_14 = uVar2;
        (**(code **)(*(long *)this_00 + 0x158))(DAT_0072d664,this_00);
      }
      if ((param_1 != (GameObject *)0x0) &&
         (iVar7 = (**(code **)(*(long *)param_1 + 0x6f8))(param_1), iVar7 == 0x19)) {
        if (this[0x99b] == (PlayerObject)0x0) {
          dVar15 = 0.0;
        }
        else {
          dVar15 = DAT_0072d650;
        }
        (**(code **)(*(long *)this_00 + 0x158))
                  ((float)(dVar15 + DAT_0072d668 * *(double *)(this + 0x908)),this_00);
      }
      pcVar13 = *(code **)(*(long *)this_00 + 0xb8);
      pCVar8 = (CCPoint *)(**(code **)(*(long *)this + 0xc0))(this);
      cocos2d::CCPoint::operator+(pCVar8,(CCPoint *)&local_18);
      (*pcVar13)(this_00,(CCPoint *)&local_10);
      cocos2d::CCParticleSystem::resetSystem(this_00);
    }
  }
  if (this[0x588] == (PlayerObject)0x0) {
    placeStreakPoint(this);
    this[0x588] = (PlayerObject)0x1;
  }
  if ((this[0x9e4] == (PlayerObject)0x0) && (this[0x9bc] == (PlayerObject)0x0)) {
    if (this[0x995] == (PlayerObject)0x0) {
      if (this[0x996] != (PlayerObject)0x0) {
        playDynamicSpiderRun(this);
      }
    }
    else {
      uVar12 = *(undefined8 *)(this + 0x878);
      FUN_00e18d28(&local_10,this + 0xbe0);
                    /* try { // try from 0072d4ac to 0072d4af has its CatchHandler @ 0072d624 */
      CCAnimatedSprite::runAnimation(uVar12,&local_10);
      if ((undefined *)(local_10 + -0x18) != PTR_DAT_0132efe8) {
        if (PTR_pthread_create_0132c8e8 == (undefined *)0x0) {
          iVar7 = *(int *)(local_10 + -8);
          *(int *)(local_10 + -8) = iVar7 + -1;
        }
        else {
          piVar11 = (int *)(local_10 + -8);
          do {
            iVar7 = *piVar11;
            cVar4 = '\x01';
            bVar3 = (bool)ExclusiveMonitorPass(piVar11,0x10);
            if (bVar3) {
              *piVar11 = iVar7 + -1;
              cVar4 = ExclusiveMonitorsStatus();
            }
          } while (cVar4 != '\0');
        }
        if (iVar7 < 1) {
          operator_delete((undefined *)(local_10 + -0x18));
        }
      }
    }
  }
  this[0x9e4] = (PlayerObject)0x1;
  this[0xa01] = (PlayerObject)!param_2;
  if (dVar16 * (double)iVar5 <= 5.0) {
    this[0x999] = (PlayerObject)0x1;
    *(undefined8 *)(this + 0x9e8) = *(undefined8 *)(this + 0xa70);
  }
  this[0x7c8] = (PlayerObject)0x1;
  *(undefined4 *)(this + 0xaac) = 2;
  bVar3 = SUB81(this,0);
  if (((this[0x993] != (PlayerObject)0x0) ||
      (((this[0x708] != (PlayerObject)0x0 || (this[0x989] != (PlayerObject)0x0)) &&
       (stopRotation(bVar3,1), this[0x993] != (PlayerObject)0x0)))) &&
     (((this[0x658] == (PlayerObject)0x0 || (this[0x988] != (PlayerObject)0x0)) ||
      (stopRotation(bVar3,1), this[0x993] != (PlayerObject)0x0)))) {
    if (this[0x709] == (PlayerObject)0x0) {
      PVar1 = this[0x708];
    }
    else {
      stopRotation(bVar3,0);
      if (this[0x993] == (PlayerObject)0x0) goto LAB_0072d164;
      PVar1 = this[0x708];
    }
    if ((PVar1 != (PlayerObject)0x0) || (runRotateAction(bVar3,0), this[0x993] != (PlayerObject)0x0)
       ) goto LAB_0072d0d4;
  }
LAB_0072d164:
  cVar4 = isFlying(this);
  if ((cVar4 == '\0') &&
     (((this[0x988] == (PlayerObject)0x0 && (this[0x989] == (PlayerObject)0x0)) &&
      (fVar14 = (float)(**(code **)(*(long *)this + 0x160))(this), (int)fVar14 % 0x5a != 0)))) {
    stopRotation(bVar3,1);
  }
LAB_0072d0d4:
  pCVar8 = (CCPoint *)(**(code **)(*(long *)this + 0xc0))(this);
  cocos2d::CCPoint::operator=((CCPoint *)(this + 0xa04),pCVar8);
  cVar4 = isFlying(this);
  if ((cVar4 == '\0') && (this[0x7c3] != (PlayerObject)0x0)) {
    deactivateStreak(this,false);
    this[0x951] = (PlayerObject)0x1;
  }
  this[0x7c3] = (PlayerObject)0x0;
  if (local_8 != *(long *)PTR___stack_chk_guard_0132a970) {
                    /* WARNING: Subroutine does not return */
    __stack_chk_fail();
  }
  return;
}


/* END FUNCTION 0072cfd0 */

/* SOURCE: Dropbox extraction part-00035.c */
/* ===== 0072ea78 collidedWithObjectInternal ===== */
/* ABI signature: undefined __thiscall collidedWithObjectInternal(PlayerObject * this, float param_1, GameObject * param_2, CCRect param_3, bool param_4) */

/* PlayerObject::collidedWithObjectInternal(float, GameObject*, cocos2d::CCRect, bool) */

void __thiscall
PlayerObject::collidedWithObjectInternal
          (float param_1,PlayerObject *this,GameObject *param_2,CCRect *param_4,char param_5)

{
  byte bVar1;
  GameObject GVar2;
  bool bVar3;
  bool bVar4;
  bool bVar5;
  byte bVar6;
  bool bVar7;
  undefined4 uVar8;
  undefined4 uVar9;
  bool bVar10;
  bool bVar11;
  PlayerObject PVar12;
  PlayerObject PVar13;
  bool bVar14;
  bool bVar15;
  char cVar16;
  char cVar17;
  undefined1 uVar18;
  int iVar19;
  int iVar20;
  CCRect *pCVar21;
  CCPoint *pCVar22;
  long lVar23;
  float *pfVar24;
  GJBaseGameLayer *this_00;
  PlayerObject PVar25;
  GameObject *this_01;
  long *plVar26;
  GameObject *this_02;
  code *pcVar27;
  bool bVar28;
  byte bVar29;
  bool bVar30;
  float fVar31;
  float fVar32;
  float fVar33;
  float fVar34;
  double dVar35;
  double dVar36;
  double dVar37;
  double dVar38;
  float fVar39;
  float fVar40;
  double dVar41;
  double dVar42;
  double dVar43;
  float fVar44;
  double dVar45;
  float local_f4;
  float local_a4;
  double local_98;
  CCRect *local_90;
  CCPoint aCStack_58 [8];
  float local_50;
  float local_4c;
  float local_48;
  float local_44;
  float local_40;
  float local_3c;
  float local_38 [2];
  float local_30;
  float local_28;
  float local_24;
  float local_18;
  float local_14;
  long local_8;
  
  PVar12 = this[0xad0];
  PVar13 = this[0xad1];
  local_8 = *(long *)PTR___stack_chk_guard_0132a970;
  if ((PVar12 != (PlayerObject)0x0) && (PVar13 != (PlayerObject)0x0)) {
    PVar12 = (PlayerObject)(this[0xad2] == (PlayerObject)0x0);
    PVar13 = (PlayerObject)(this[0xad2] != (PlayerObject)0x0);
  }
  cVar16 = cocos2d::CCRect::equals(param_4,(CCRect *)&DAT_01342038);
  if (cVar16 == '\0') {
    this_02 = (GameObject *)0x0;
    pCVar21 = (CCRect *)(**(code **)(*(long *)this + 0x520))(this);
    cocos2d::CCRect::CCRect((CCRect *)&local_48,pCVar21);
  }
  else {
    pCVar21 = (CCRect *)(**(code **)(*(long *)this + 0x520))(this);
    cocos2d::CCRect::CCRect((CCRect *)&local_48,pCVar21);
    if (param_2 == (GameObject *)0x0) {
      this_02 = (GameObject *)0x0;
    }
    else {
      param_4 = (CCRect *)(**(code **)(*(long *)param_2 + 0x520))(param_2);
      this_02 = param_2;
    }
  }
  local_90 = (CCRect *)&local_48;
  cocos2d::CCRect::CCRect((CCRect *)local_38,param_4);
  if (((this[0xb40] == (PlayerObject)0x0) || (this[0x989] != (PlayerObject)0x0)) ||
     (this[0x988] != (PlayerObject)0x0)) {
    local_98 = 10.0;
  }
  else {
    local_98 = 5.0;
  }
  if (0 < *(int *)(this + 0xac0)) {
    local_98 = 15.0;
  }
  iVar19 = flipMod(this);
  dVar41 = (double)iVar19 * local_98;
  cVar16 = isFlying(this);
  if ((cVar16 != '\0') && (this[0xb40] == (PlayerObject)0x0)) {
    iVar19 = flipMod(this);
    dVar41 = (double)((float)iVar19 * 6.0);
  }
  if (this[0x989] == (PlayerObject)0x0) {
    if (this_02 != (GameObject *)0x0) goto LAB_0072ebe8;
LAB_0072f15c:
    GVar2 = (GameObject)0x0;
  }
  else {
    dVar35 = *(double *)(this + 0x670);
    iVar19 = flipMod(this);
    dVar41 = dVar41 + (double)iVar19 * dVar35;
    if (this_02 == (GameObject *)0x0) goto LAB_0072f15c;
LAB_0072ebe8:
    GVar2 = this_02[0x4fd];
  }
  bVar14 = param_2 == (GameObject *)0x0;
  if (bVar14 || param_1 <= 0.0) {
LAB_0072ef94:
    bVar11 = false;
    bVar3 = false;
    bVar28 = false;
    local_f4 = 0.0;
    if (this[0xb40] != (PlayerObject)0x0) goto LAB_0072efac;
LAB_0072ece8:
    if (0 < *(int *)(this + 0xb4c)) {
      local_a4 = 0.0;
      goto LAB_0072ed04;
    }
    local_a4 = 0.0;
    if (0 < *(int *)(this + 0xb50)) goto LAB_0072ed04;
    bVar1 = 0;
  }
  else {
    pCVar22 = (CCPoint *)GameObject::getLastPosition(param_2);
    cocos2d::CCPoint::CCPoint((CCPoint *)&local_50,pCVar22);
    (**(code **)(*(long *)param_2 + 0x540))(&local_28,param_2);
    fVar32 = local_24;
    fVar31 = local_28;
    fVar40 = local_4c;
    fVar44 = local_50;
    if (this[0x99b] == (PlayerObject)0x0) {
      lVar23 = (**(code **)(*(long *)this + 0xc0))(this);
      fVar39 = *(float *)(lVar23 + 4);
      fVar31 = fVar32;
      fVar44 = fVar40;
      if (this[0x99b] != (PlayerObject)0x0) goto LAB_0072ec78;
LAB_0072f19c:
      GameObject::getScalePosDelta();
      fVar40 = local_14;
    }
    else {
      pfVar24 = (float *)(**(code **)(*(long *)this + 0xc0))(this);
      fVar39 = *pfVar24;
      if (this[0x99b] == (PlayerObject)0x0) goto LAB_0072f19c;
LAB_0072ec78:
      GameObject::getScalePosDelta();
      fVar40 = local_18;
    }
    if (fVar40 != 0.0) {
      if (fVar31 <= fVar39) {
        fVar44 = fVar44 - fVar40;
      }
      else {
        fVar44 = fVar44 + fVar40;
      }
    }
    if ((local_28 == local_50) && (local_24 == local_4c)) goto LAB_0072ef94;
    if (this[0x997] != (PlayerObject)0x0) {
      if (fVar31 < fVar44) goto LAB_0072faf8;
      if (fVar44 < fVar31) goto LAB_0072eccc;
      goto LAB_0072ef94;
    }
    if (fVar44 < fVar31) {
LAB_0072faf8:
      local_f4 = (fVar31 - fVar44) / param_1;
      bVar28 = 5.0 < (double)ABS(local_f4);
      iVar19 = flipMod(this);
      PVar25 = this[0xb40];
      dVar41 = dVar41 + (double)ABS(local_f4) * (double)iVar19;
      if (PVar25 != (PlayerObject)0x0) {
        bVar11 = false;
        bVar3 = true;
        goto LAB_0072ece4;
      }
      bVar11 = false;
      bVar3 = true;
      *(double *)(this + 0x618) = (double)local_f4;
      goto LAB_0072ece8;
    }
    if (fVar44 <= fVar31) goto LAB_0072ef94;
LAB_0072eccc:
    PVar25 = this[0xb40];
    bVar3 = false;
    bVar11 = true;
    bVar28 = false;
    local_f4 = 0.0;
LAB_0072ece4:
    if (PVar25 == (PlayerObject)0x0) goto LAB_0072ece8;
LAB_0072efac:
    local_a4 = 5.0;
LAB_0072ed04:
    bVar1 = (byte)GVar2 ^ 1;
  }
  if (this[0x99b] == (PlayerObject)0x0) {
    lVar23 = (**(code **)(*(long *)this + 0xc0))(this);
    fVar44 = *(float *)(lVar23 + 4) - *(float *)(this + 0x4bc);
  }
  else {
    pfVar24 = (float *)(**(code **)(*(long *)this + 0xc0))(this);
    fVar44 = *pfVar24 - *(float *)(this + 0x4b8);
  }
  dVar45 = (double)fVar44;
  (**(code **)(*(long *)this + 0xc0))(this);
  lVar23 = (**(code **)(*(long *)this + 0xc0))(this);
  fVar40 = *(float *)(lVar23 + 4);
  fVar44 = local_3c * 0.5;
  iVar19 = flipMod(this);
  dVar35 = (double)(fVar40 - (float)iVar19 * fVar44) + dVar41;
  lVar23 = (**(code **)(*(long *)this + 0xc0))(this);
  fVar44 = local_3c;
  fVar40 = *(float *)(lVar23 + 4);
  iVar19 = flipMod(this);
  dVar36 = dVar35 - dVar45;
  (**(code **)(*(long *)this + 0xc0))(this);
  bVar10 = dVar45 < 0.0;
  if (this[0x997] == (PlayerObject)0x0) {
    bVar10 = dVar45 != 0.0 && !bVar10;
  }
  fVar31 = (float)cocos2d::CCRect::getMinX((CCRect *)local_38);
  fVar32 = (float)cocos2d::CCRect::getMaxX((CCRect *)local_38);
  fVar39 = (float)cocos2d::CCRect::getMaxY((CCRect *)local_38);
  dVar43 = (double)fVar39;
  fVar33 = (float)cocos2d::CCRect::getMinY((CCRect *)local_38);
  uVar9 = DAT_007304ec;
  uVar8 = DAT_007304e8;
  dVar42 = (double)fVar33;
  if ((this[0x994] != (PlayerObject)0x0) && (*(int *)(this + 0xb48) < 1)) {
    bVar10 = true;
    bVar30 = false;
    goto LAB_0072f400;
  }
  if (this[0x988] == (PlayerObject)0x0) {
    if ((this[0x989] != (PlayerObject)0x0) || (*(long *)(this + 0x6e0) != 0)) {
      bVar29 = (byte)this[0x989] | this_02 == (GameObject *)0x0;
      goto LAB_0072ee48;
    }
LAB_0072f470:
    bVar4 = false;
    bVar5 = false;
    bVar6 = 0;
  }
  else {
    bVar29 = 1;
LAB_0072ee48:
    plVar26 = *(long **)(this + 0x6d8);
    if (plVar26 == (long *)0x0) goto LAB_0072f470;
    bVar6 = 0;
    bVar4 = false;
    bVar5 = false;
    do {
      this_01 = (GameObject *)plVar26[2];
      if ((bVar29 != 0) || (*(GameObject **)(this + 0x668) == this_01)) {
LAB_0072f064:
                    /* try { // try from 0072f07c to 0072f07f has its CatchHandler @ 007304b0 */
        (**(code **)(*(long *)this_01 + 0x528))((CCRect *)&local_28,uVar8,uVar9,this_01);
                    /* try { // try from 0072f088 to 0072f08b has its CatchHandler @ 007304b4 */
        cVar16 = cocos2d::CCRect::intersectsRect((CCRect *)local_38,(CCRect *)&local_28);
        if (cVar16 == '\0') goto joined_r0x0072f29c;
                    /* try { // try from 0072f0ac to 0072f0af has its CatchHandler @ 007304b8 */
        (**(code **)(*(long *)this_01 + 0x528))((CCRect *)&local_18,uVar8,uVar9,this_01);
                    /* try { // try from 0072f0b8 to 0072f0bb has its CatchHandler @ 007304bc */
        cVar16 = cocos2d::CCRect::intersectsRect(local_90,(CCRect *)&local_18);
        if (cVar16 == '\0') goto joined_r0x0072f29c;
        cocos2d::CCRect::CCRect((CCRect *)&local_18,(CCRect *)local_38);
        dVar38 = (double)GameObject::slopeYPos(this_01,(CCRect *)&local_18);
        cVar16 = GameObject::slopeFloorTop(this_01);
        dVar37 = dVar38 - 2.0;
        if (dVar38 + 2.0 < dVar43) {
          if (dVar37 <= dVar42) {
            if (cVar16 == '\0') goto LAB_0072f25c;
            goto LAB_0072f120;
          }
LAB_0072f278:
          bVar6 = 1;
          if (!bVar4) goto LAB_0072eec0;
          goto LAB_0072eebc;
        }
        if (cVar16 == '\0') {
          if (dVar37 <= dVar42) {
            bVar5 = true;
LAB_0072f25c:
            bVar6 = 1;
            if (*(GameObject **)(this + 0x668) == this_01) goto LAB_0072f120;
          }
          else {
            bVar6 = 1;
            bVar5 = true;
          }
          goto joined_r0x0072f29c;
        }
        if (*(GameObject **)(this + 0x668) == this_01) {
          bVar5 = true;
        }
        if (dVar42 < dVar37) goto LAB_0072f278;
LAB_0072f120:
        bVar6 = 1;
        bVar4 = true;
        if (!bVar5) goto LAB_0072eec0;
LAB_0072f130:
        bVar4 = true;
        bVar5 = true;
        break;
      }
                    /* try { // try from 0072ee90 to 0072ee93 has its CatchHandler @ 007304a8 */
      pCVar21 = (CCRect *)(**(code **)(*(long *)this_01 + 0x520))(this_01);
                    /* try { // try from 0072ee94 to 0072ee97 has its CatchHandler @ 007304ac */
      fVar34 = (float)cocos2d::CCRect::getMinX(pCVar21);
                    /* try { // try from 0072eea8 to 0072eeab has its CatchHandler @ 007304d8 */
      pfVar24 = (float *)(**(code **)(*(long *)this_02 + 0xc0))(this_02);
      if (fVar34 < *pfVar24) {
                    /* try { // try from 0072f03c to 0072f03f has its CatchHandler @ 007304dc */
        pCVar21 = (CCRect *)(**(code **)(*(long *)this_01 + 0x520))(this_01);
                    /* try { // try from 0072f040 to 0072f043 has its CatchHandler @ 007304e0 */
        fVar34 = (float)cocos2d::CCRect::getMaxX(pCVar21);
                    /* try { // try from 0072f054 to 0072f057 has its CatchHandler @ 007304e4 */
        pfVar24 = (float *)(**(code **)(*(long *)this_02 + 0xc0))(this_02);
        if (*pfVar24 < fVar34) goto LAB_0072f064;
      }
joined_r0x0072f29c:
      if (bVar4) {
LAB_0072eebc:
        if (bVar5) goto LAB_0072f130;
      }
LAB_0072eec0:
      plVar26 = (long *)*plVar26;
    } while (plVar26 != (long *)0x0);
  }
  if (this_02 == (GameObject *)0x0) {
    bVar15 = false;
  }
  else {
    iVar20 = (**(code **)(*(long *)this_02 + 0x6f8))(this_02);
    bVar15 = iVar20 == 0x15;
  }
  bVar29 = 1;
  cocos2d::CCRect::CCRect
            ((CCRect *)&local_28,local_48 + local_a4 * 0.5,local_44,local_40 - local_a4,local_3c);
  cVar16 = isInNormalMode(this);
  PVar25 = (PlayerObject)0x0;
  if (this[0x997] == (PlayerObject)0x0) {
LAB_0072ef2c:
    if ((dVar42 < dVar35) && (dVar42 < dVar36)) goto LAB_0072f1f0;
LAB_0072ef44:
    if (this[0xb40] != (PlayerObject)0x0) {
      if (((!bVar10) || (bVar15 == false)) || (this[0x966] != (PlayerObject)0x0)) {
        bVar30 = true;
        if (this[0x988] != (PlayerObject)0x0) {
          bVar7 = false;
          goto LAB_0072ef70;
        }
        goto LAB_0072f204;
      }
      if (this[0x988] != (PlayerObject)0x0) {
        bVar7 = true;
        goto LAB_0072ef70;
      }
      bVar30 = true;
      bVar7 = true;
      if (this[0x989] != (PlayerObject)0x0) goto LAB_0072ef70;
      goto LAB_0072f22c;
    }
    bVar30 = true;
    bVar7 = false;
  }
  else {
    cVar17 = isFlying(this);
    if ((cVar17 != '\0') || (bVar29 = 0, this[0x993] != (PlayerObject)0x0)) {
      bVar29 = (byte)GVar2 ^ 1;
    }
    PVar25 = this[0x997];
    if (PVar25 == (PlayerObject)0x0) goto LAB_0072ef2c;
    if ((dVar43 <= dVar35) || (dVar43 <= dVar36)) goto LAB_0072ef44;
LAB_0072f1f0:
    if (this[0xb40] == (PlayerObject)0x0) {
      bVar30 = false;
      bVar7 = false;
    }
    else {
      bVar30 = false;
      if (this[0x988] == (PlayerObject)0x0) {
LAB_0072f204:
        bVar7 = false;
        if (this[0x989] != (PlayerObject)0x0) {
          if (bVar30 == false) goto LAB_0072f214;
LAB_0072ef70:
          bVar30 = true;
          if (this[0x990] == (PlayerObject)0x0) {
            bVar6 = 0;
          }
        }
      }
      else {
LAB_0072f214:
        bVar7 = false;
        bVar30 = false;
        if (this[0x990] != (PlayerObject)0x0) {
          bVar6 = 0;
        }
      }
LAB_0072f22c:
      if (param_5 == '\0') {
        cVar17 = cocos2d::CCRect::intersectsRect((CCRect *)&local_28,(CCRect *)local_38);
        if (cVar17 == '\0') {
          bVar10 = true;
          goto LAB_0072f400;
        }
        PVar25 = this[0x997];
      }
    }
  }
  dVar41 = (double)(fVar40 - (float)-iVar19 * fVar44 * 0.5) - dVar41;
  iVar19 = (int)this;
  if ((bVar29 == 0) && (bVar1 == 0)) {
    bVar10 = true;
joined_r0x0072f2f0:
    if (PVar25 == (PlayerObject)0x0) goto LAB_0072f5a8;
LAB_0072f2f4:
    bVar29 = 1;
    goto LAB_0072f2f8;
  }
  if (PVar25 == (PlayerObject)0x0) {
    if ((dVar35 < dVar43) && (bVar10 = true, dVar36 < dVar43)) {
LAB_0072f5a8:
      cVar17 = isFlying(this);
      if (((cVar17 != '\0') || (this[0x993] != (PlayerObject)0x0)) && (GVar2 == (GameObject)0x0))
      goto LAB_0072f2f4;
      if (bVar1 == 0) goto LAB_0072f400;
      bVar29 = 0;
LAB_0072f2f8:
      if (bVar10) {
        PVar25 = this[0x997];
        dVar45 = dVar41 - dVar45;
        if (PVar25 != (PlayerObject)0x0) {
          dVar45 = dVar36;
          dVar41 = dVar35;
        }
        if (this_02 == (GameObject *)0x0) {
          iVar20 = 0;
        }
        else {
          iVar20 = *(int *)(this_02 + 900);
        }
        if ((dVar41 <= dVar42) || (dVar45 <= dVar42)) {
          if (PVar25 == (PlayerObject)0x0) {
LAB_0072f32c:
            if ((bVar15 == false) || (this[0x992] == (PlayerObject)0x0)) goto LAB_0072f5dc;
            if (this[0xb40] == (PlayerObject)0x0) {
              (**(code **)(*(long *)this + 0x528))
                        ((CCRect *)&local_18,DAT_007304f0,DAT_007304f0,this);
              cVar16 = cocos2d::CCRect::intersectsRect((CCRect *)local_38,(CCRect *)&local_18);
              if (cVar16 != '\0') goto LAB_0072f3e0;
              bVar10 = false;
              goto LAB_0072f400;
            }
            dVar41 = *(double *)(this + 0x978);
            if (dVar41 < 0.0) goto LAB_0072f34c;
LAB_0072f5e8:
            if (bVar6 <= (bVar4 ^ 1U)) {
              if (((bVar30 != false) && (iVar20 = flipMod(this), 0.0 < dVar41 * (double)iVar20)) &&
                 (*(long *)(this + 0xc18) != 0)) {
                gameEventTriggered(this,6,0);
              }
              pcVar27 = *(code **)(*(long *)this + 0xb8);
              pfVar24 = (float *)(**(code **)(*(long *)this + 0xc0))(this);
              cocos2d::CCPoint::CCPoint
                        ((CCPoint *)&local_18,*pfVar24,(float)(dVar42 - (double)(local_3c * 0.5)));
              (*pcVar27)(this,(CCPoint *)&local_18);
              if (cVar16 != '\0') {
                checkSnapJumpToObject(this,this_02);
              }
              if (bVar29 < bVar1) {
                setYVelocity(0.0,iVar19);
LAB_0072f678:
                if (this[0x997] == (PlayerObject)0x0) {
                  if (bVar30 <= bVar15) {
                    if (bVar30 == false) goto LAB_007301e4;
                  }
                  else if (GVar2 == (GameObject)0x0) {
                    updateCollideTop(this,fVar33,this_02);
                  }
                }
                else if (bVar30 <= bVar15) {
                  if (bVar30 == false) goto LAB_007301b4;
                }
                else if (GVar2 == (GameObject)0x0) {
                  updateCollideTop(this,fVar39,this_02);
                }
                if (this[0xb40] != (PlayerObject)0x0) {
                  exitPlatformerAnimateJump(this);
                }
              }
              else {
                uVar18 = false;
                if (this[0x997] == (PlayerObject)0x0) {
                  uVar18 = isFlying(this);
                }
                if (bVar30 != false) {
                  hitGroundNoJump(this,this_02,(bool)uVar18);
                  goto LAB_0072f678;
                }
                hitGround(this,this_02,(bool)uVar18);
                if (this[0x997] == (PlayerObject)0x0) {
LAB_007301e4:
                  updateCollideBottom(this,fVar39,this_02);
                }
                else {
LAB_007301b4:
                  updateCollideBottom(this,fVar33,this_02);
                }
                updateLastGroundObject(this,param_2);
                *(double *)(this + 0x618) = (double)local_f4;
              }
              if (((cVar16 != '\0') && (0 < *(int *)(this + 0xb44))) &&
                 (this[0x7c0] != (PlayerObject)0x0)) {
                this[0x95d] = (PlayerObject)0x0;
              }
              cVar16 = isFlying(this);
              if ((cVar16 != '\0') && (bVar3 != false)) {
                if (bVar30 != false) {
                  setYVelocity(*(double *)(this + 0x618),iVar19);
                  goto LAB_0072f7f4;
                }
                goto LAB_0072f7fc;
              }
              goto LAB_0072ff24;
            }
          }
          else {
LAB_0072f5dc:
            dVar41 = *(double *)(this + 0x978);
            if (0.0 <= dVar41) goto LAB_0072f5e8;
            if (this[0xb40] != (PlayerObject)0x0) {
LAB_0072f34c:
              if (0.0 < *(double *)(this + 0x620)) goto LAB_0072f5e8;
            }
            if ((bVar28) || (this[0x989] != (PlayerObject)0x0)) goto LAB_0072f5e8;
          }
          if (PVar25 == (PlayerObject)0x0) {
            if ((bVar30 == false) || (!bVar11)) {
              bVar10 = false;
            }
            else {
              pcVar27 = *(code **)(*(long *)this + 0xb8);
              pfVar24 = (float *)(**(code **)(*(long *)this + 0xc0))(this);
              cocos2d::CCPoint::CCPoint
                        ((CCPoint *)&local_18,*pfVar24,(float)(dVar42 - (double)(local_3c * 0.5)));
              (*pcVar27)(this,(CCPoint *)&local_18);
              uVar18 = false;
              if (this[0x997] != (PlayerObject)0x0) {
                uVar18 = isFlying(this);
              }
              hitGroundNoJump(this,this_02,(bool)uVar18);
              if (bVar15 < ((byte)GVar2 ^ 1)) {
                updateCollideTop(this,fVar33,this_02);
              }
              setYVelocity(dVar41,iVar19);
              dVar41 = *(double *)(this + 0x618) - 1.0;
              if (*(double *)(this + 0x978) <= *(double *)(this + 0x618) - 1.0) {
                dVar41 = *(double *)(this + 0x978);
              }
              setYVelocity(dVar41,iVar19);
              didHitHead(this);
              if (bVar7) {
                this[0x966] = (PlayerObject)0x1;
                if (*(GJBaseGameLayer **)(this + 0xc18) == (GJBaseGameLayer *)0x0) {
                  bVar30 = true;
                  bVar10 = false;
                  GameObject::destroyObject(this_02);
                }
                else {
                  bVar30 = true;
                  bVar10 = false;
                  GJBaseGameLayer::destroyObject(*(GJBaseGameLayer **)(this + 0xc18),this_02);
                }
              }
              else {
                bVar30 = true;
                bVar10 = false;
              }
            }
          }
          else {
            bVar10 = false;
            if (bVar30 < bVar3) {
              pcVar27 = *(code **)(*(long *)this + 0xb8);
              pfVar24 = (float *)(**(code **)(*(long *)this + 0xc0))(this);
              cocos2d::CCPoint::CCPoint
                        ((CCPoint *)&local_18,*pfVar24,(float)(dVar42 - (double)(local_3c * 0.5)));
              (*pcVar27)(this,(CCPoint *)&local_18);
              uVar18 = false;
              if (this[0x997] != (PlayerObject)0x0) {
                uVar18 = isFlying(this);
              }
              hitGround(this,this_02,(bool)uVar18);
              updateCollideBottom(this,fVar33,this_02);
              updateLastGroundObject(this,param_2);
              *(double *)(this + 0x618) = (double)local_f4;
              setYVelocity(dVar41,iVar19);
              dVar41 = *(double *)(this + 0x618);
              if (*(double *)(this + 0x978) <= *(double *)(this + 0x618)) {
                dVar41 = *(double *)(this + 0x978);
              }
              bVar10 = false;
              setYVelocity(dVar41,iVar19);
            }
          }
        }
        else if (PVar25 == (PlayerObject)0x0) {
          if (iVar20 == *(int *)(this + 0x5cc)) goto LAB_0072f32c;
        }
        else if (iVar20 == *(int *)(this + 0x5c8)) goto LAB_0072f5dc;
      }
LAB_0072f400:
      if (this[0xb40] != (PlayerObject)0x0) {
        pCVar22 = (CCPoint *)(**(code **)(*(long *)this + 0xc0))(this);
        cocos2d::CCPoint::CCPoint(aCStack_58,pCVar22);
        (**(code **)(*(long *)this + 0xc0))(this);
        (**(code **)(*(long *)this + 0xc0))(this);
        lVar23 = (**(code **)(*(long *)this + 0xc0))(this);
        fVar44 = local_3c;
        fVar33 = *(float *)(lVar23 + 4);
        lVar23 = (**(code **)(*(long *)this + 0xc0))(this);
        fVar40 = local_3c;
        fVar39 = *(float *)(lVar23 + 4);
        if (bVar14 || param_1 <= 0.0) {
          param_1 = 0.0;
          bVar28 = false;
          bVar11 = false;
        }
        else {
          pCVar22 = (CCPoint *)GameObject::getLastPosition(param_2);
          cocos2d::CCPoint::CCPoint((CCPoint *)&local_50,pCVar22);
          (**(code **)(*(long *)param_2 + 0x540))(&local_28,param_2);
          if (this[0x99b] == (PlayerObject)0x0) {
            lVar23 = (**(code **)(*(long *)this + 0xc0))(this);
            fVar34 = *(float *)(lVar23 + 4);
          }
          else {
            pfVar24 = (float *)(**(code **)(*(long *)this + 0xc0))(this);
            fVar34 = *pfVar24;
          }
          if (this[0x99b] == (PlayerObject)0x0) {
            GameObject::getScalePosDelta();
            local_24 = local_28;
            local_4c = local_50;
            local_14 = local_18;
          }
          else {
            GameObject::getScalePosDelta();
          }
          bVar11 = local_14 + (local_24 - local_4c) < 0.0;
          bVar28 = 0.0 < (local_24 - local_4c) - local_14;
          if (local_24 <= fVar34) {
            local_4c = local_4c - local_14;
          }
          else {
            local_4c = local_4c + local_14;
          }
          param_1 = (local_24 - local_4c) / param_1;
        }
        if (((this[0x988] != (PlayerObject)0x0) || (this[0x989] != (PlayerObject)0x0)) ||
           (*(double *)(this + 0xa70) - *(double *)(this + 0xb20) < DAT_007304f8)) {
          lVar23 = (**(code **)(*(long *)this + 0xc0))(this);
          fVar44 = *(float *)(lVar23 + 4);
          fVar40 = local_3c * 0.5;
          iVar19 = flipMod(this);
          dVar41 = (double)(fVar44 + (float)iVar19 * fVar40);
          lVar23 = (**(code **)(*(long *)this + 0xc0))(this);
          local_98 = (double)*(float *)(lVar23 + 4);
        }
        else {
          dVar41 = (double)(fVar33 + fVar44 * 0.5) - local_98;
          local_98 = (double)(fVar39 - fVar40 * 0.5) + local_98;
        }
        if (bVar14) {
          bVar14 = false;
LAB_0072f9d4:
          bVar3 = false;
        }
        else {
          bVar14 = param_2 == *(GameObject **)(this + 0x5f8);
          if (param_2 != *(GameObject **)(this + 0x600)) goto LAB_0072f9d4;
          bVar3 = true;
        }
        cocos2d::CCRect::CCRect
                  ((CCRect *)&local_18,local_48,local_44 + local_a4 * 0.5,local_40,
                   local_3c - local_a4);
        if (((GVar2 == (GameObject)0x0) &&
            (((cVar16 = cocos2d::CCRect::intersectsRect((CCRect *)&local_18,(CCRect *)local_38),
              cVar16 != '\0' || (bVar14)) || (bVar3)))) &&
           (((dVar41 < dVar43 && (dVar42 < dVar41)) || ((local_98 < dVar43 && (dVar42 < local_98))))
           )) {
          *(double *)(this + 0x638) = (double)param_1;
          if ((bVar14) ||
             ((pfVar24 = (float *)(**(code **)(*(long *)this + 0xc0))(this),
              local_38[0] + local_30 * 0.5 < *pfVar24 && (!bVar3)))) {
            updateCollideLeft(this,fVar32,this_02);
            pcVar27 = *(code **)(*(long *)this + 0xb8);
            lVar23 = (**(code **)(*(long *)this + 0xc0))(this);
            cocos2d::CCPoint::CCPoint
                      ((CCPoint *)&local_28,local_40 * 0.5 + fVar32,*(float *)(lVar23 + 4));
            (*pcVar27)(this,(CCPoint *)&local_28);
            if ((*(double *)(this + 0xac8) < 0.0) && ((byte)PVar13 <= (bVar11 ^ 1U))) {
              *(undefined8 *)(this + 0xac8) = 0;
            }
            if ((this[0x9bc] != (PlayerObject)0x0) &&
               ((*(long *)(this + 0x578) == 0 ||
                (*(char *)(*(long *)(this + 0x578) + 0x72c) == '\0')))) {
              stopDashing(this);
              this[0x95d] = (PlayerObject)0x0;
            }
            if (this[0xb29] != (PlayerObject)0x0) {
              *(undefined4 *)(this + 0xb0c) = 0;
            }
          }
          else {
            updateCollideRight(this,fVar31,this_02);
            pcVar27 = *(code **)(*(long *)this + 0xb8);
            lVar23 = (**(code **)(*(long *)this + 0xc0))(this);
            cocos2d::CCPoint::CCPoint
                      ((CCPoint *)&local_28,fVar31 - local_40 * 0.5,*(float *)(lVar23 + 4));
            (*pcVar27)(this,(CCPoint *)&local_28);
            if ((0.0 < *(double *)(this + 0xac8)) && ((byte)PVar12 <= (bVar28 ^ 1U))) {
              *(undefined8 *)(this + 0xac8) = 0;
            }
            if ((this[0x9bc] != (PlayerObject)0x0) &&
               ((*(long *)(this + 0x578) == 0 ||
                (*(char *)(*(long *)(this + 0x578) + 0x72c) == '\0')))) {
              stopDashing(this);
              this[0x95d] = (PlayerObject)0x0;
            }
            if (this[0xb2a] != (PlayerObject)0x0) {
              *(undefined4 *)(this + 0xb0c) = 0;
            }
          }
        }
      }
      cVar16 = '\0';
      if ((!bVar10) || (this[0xb40] != (PlayerObject)0x0 || GVar2 != (GameObject)0x0))
      goto LAB_0072f420;
      (**(code **)(*(long *)this + 0x528))((CCRect *)&local_18,DAT_007304f0,DAT_007304f0,this);
      cVar16 = cocos2d::CCRect::intersectsRect((CCRect *)local_38,(CCRect *)&local_18);
      if (cVar16 != '\0') {
        if ((bVar30 != false) && (cVar17 = isSafeFlip(this,DAT_00730500), cVar17 != '\0')) {
          if (this[0x997] == (PlayerObject)0x0) {
            pcVar27 = *(code **)(*(long *)this + 0xb8);
            pfVar24 = (float *)(**(code **)(*(long *)this + 0xc0))(this);
            fVar44 = *pfVar24;
            dVar42 = dVar42 - (double)(local_3c * 0.5);
          }
          else {
            pcVar27 = *(code **)(*(long *)this + 0xb8);
            pfVar24 = (float *)(**(code **)(*(long *)this + 0xc0))(this);
            fVar44 = *pfVar24;
            dVar42 = (double)(local_3c * 0.5) + dVar43;
          }
          cocos2d::CCPoint::CCPoint((CCPoint *)&local_28,fVar44,(float)dVar42);
          (*pcVar27)(this,(CCPoint *)&local_28);
          hitGround(this,this_02,true);
          this[0x9e4] = (PlayerObject)0x0;
          goto LAB_0072f420;
        }
        if (this[0x996] != (PlayerObject)0x0) {
          fVar44 = (float)cocos2d::CCRect::getMaxX((CCRect *)local_38);
          fVar40 = (float)cocos2d::CCRect::getMaxX((CCRect *)&local_18);
          if ((fVar44 < fVar40) && (cVar17 = isSafeSpiderFlip(this,DAT_00730504), cVar17 != '\0'))
          goto LAB_0072f420;
        }
        if ((this_02 != (GameObject *)0x0) &&
           (iVar19 = (**(code **)(*(long *)this_02 + 0x6f8))(this_02), iVar19 == 0x15)) {
          if (*(GJBaseGameLayer **)(this + 0xc18) == (GJBaseGameLayer *)0x0) {
            GameObject::destroyObject(this_02);
          }
          else {
            GJBaseGameLayer::destroyObject(*(GJBaseGameLayer **)(this + 0xc18),this_02);
          }
          goto LAB_0072f420;
        }
        if (this[0x7c5] == (PlayerObject)0x0) {
          lVar23 = GameManager::sharedState();
          (**(code **)(**(long **)(lVar23 + 0x1d8) + 0x500))(*(long **)(lVar23 + 0x1d8),this,0);
          goto LAB_0072f420;
        }
        if (this[0xc3c] == (PlayerObject)0x0) {
          this[0x95c] = (PlayerObject)0x1;
          goto LAB_0072f420;
        }
      }
      cVar16 = '\0';
      goto LAB_0072f420;
    }
LAB_0072f49c:
    dVar38 = *(double *)(this + 0x978);
    if ((((0.0 < dVar38) && (!bVar28)) && (this[0x989] == (PlayerObject)0x0)) ||
       ((bVar5 ^ 1U) < bVar6)) {
      if (PVar25 == (PlayerObject)0x0) {
        bVar10 = false;
        if (bVar30 < bVar3) {
          pcVar27 = *(code **)(*(long *)this + 0xb8);
          pfVar24 = (float *)(**(code **)(*(long *)this + 0xc0))(this);
          cocos2d::CCPoint::CCPoint
                    ((CCPoint *)&local_18,*pfVar24,(float)((double)(local_3c * 0.5) + dVar43));
          (*pcVar27)(this,(CCPoint *)&local_18);
          uVar18 = false;
          if (this[0x997] != (PlayerObject)0x0) {
            uVar18 = isFlying(this);
          }
          hitGround(this,this_02,(bool)uVar18);
          updateCollideBottom(this,fVar39,this_02);
          updateLastGroundObject(this,param_2);
          *(double *)(this + 0x618) = (double)local_f4;
          setYVelocity(dVar38,iVar19);
          dVar38 = *(double *)(this + 0x618);
          if (*(double *)(this + 0x618) <= *(double *)(this + 0x978)) {
            dVar38 = *(double *)(this + 0x978);
          }
          bVar10 = false;
          setYVelocity(dVar38,iVar19);
          if (this[0x997] != (PlayerObject)0x0) goto LAB_0072f2f4;
        }
        goto LAB_0072f5a8;
      }
      if ((bVar30 != false) && (bVar11)) {
        pcVar27 = *(code **)(*(long *)this + 0xb8);
        pfVar24 = (float *)(**(code **)(*(long *)this + 0xc0))(this);
        cocos2d::CCPoint::CCPoint
                  ((CCPoint *)&local_18,*pfVar24,(float)((double)(local_3c * 0.5) + dVar43));
        (*pcVar27)(this,(CCPoint *)&local_18);
        uVar18 = false;
        if (this[0x997] != (PlayerObject)0x0) {
          uVar18 = isFlying(this);
        }
        hitGroundNoJump(this,this_02,(bool)uVar18);
        if (bVar15 < ((byte)GVar2 ^ 1)) {
          updateCollideTop(this,fVar39,this_02);
        }
        setYVelocity((double)(float)dVar38,iVar19);
        dVar38 = *(double *)(this + 0x618) + 1.0;
        if (*(double *)(this + 0x618) + 1.0 <= *(double *)(this + 0x978)) {
          dVar38 = *(double *)(this + 0x978);
        }
        setYVelocity(dVar38,iVar19);
        didHitHead(this);
        if (!bVar7) goto LAB_00730398;
        this[0x966] = (PlayerObject)0x1;
        if (*(GJBaseGameLayer **)(this + 0xc18) != (GJBaseGameLayer *)0x0) {
          GJBaseGameLayer::destroyObject(*(GJBaseGameLayer **)(this + 0xc18),this_02);
          PVar25 = this[0x997];
          goto joined_r0x0072fe28;
        }
        bVar10 = false;
        GameObject::destroyObject(this_02);
        PVar25 = this[0x997];
        goto joined_r0x0072f2f0;
      }
      bVar10 = false;
      bVar29 = 1;
      goto LAB_0072f2f8;
    }
    if (((bVar30 != false) && (iVar20 = flipMod(this), 0.0 < dVar38 * (double)iVar20)) &&
       (*(long *)(this + 0xc18) != 0)) {
      gameEventTriggered(this,6,0);
    }
    pcVar27 = *(code **)(*(long *)this + 0xb8);
    pfVar24 = (float *)(**(code **)(*(long *)this + 0xc0))(this);
    cocos2d::CCPoint::CCPoint
              ((CCPoint *)&local_18,*pfVar24,(float)((double)(local_3c * 0.5) + dVar43));
    (*pcVar27)(this,(CCPoint *)&local_18);
    if (cVar16 != '\0') {
      checkSnapJumpToObject(this,this_02);
    }
    if (bVar29 < bVar1) {
      setYVelocity(0.0,iVar19);
LAB_0072fc88:
      if (this[0x997] == (PlayerObject)0x0) {
        if (bVar30 <= bVar15) {
          if (bVar30 == false) goto LAB_0072ff78;
        }
        else if (GVar2 == (GameObject)0x0) {
          updateCollideTop(this,fVar33,this_02);
        }
      }
      else if (bVar30 <= bVar15) {
        if (bVar30 == false) goto LAB_0072f780;
      }
      else if (GVar2 == (GameObject)0x0) {
        updateCollideTop(this,fVar39,this_02);
      }
      if (this[0xb40] != (PlayerObject)0x0) {
        exitPlatformerAnimateJump(this);
      }
    }
    else {
      uVar18 = false;
      if (this[0x997] != (PlayerObject)0x0) {
        uVar18 = isFlying(this);
      }
      if (bVar30 != false) {
        hitGroundNoJump(this,this_02,(bool)uVar18);
        goto LAB_0072fc88;
      }
      hitGround(this,this_02,(bool)uVar18);
      if (this[0x997] == (PlayerObject)0x0) {
LAB_0072ff78:
        updateCollideBottom(this,fVar39,this_02);
      }
      else {
LAB_0072f780:
        updateCollideBottom(this,fVar33,this_02);
      }
      updateLastGroundObject(this,param_2);
      *(double *)(this + 0x618) = (double)local_f4;
    }
    if (((cVar16 != '\0') && (0 < *(int *)(this + 0xb44))) && (this[0x7c0] != (PlayerObject)0x0)) {
      this[0x95d] = (PlayerObject)0x0;
    }
    cVar16 = isFlying(this);
    if ((cVar16 == '\0') || (bVar3 == false)) {
LAB_0072ff24:
      if (bVar30 != false) {
LAB_0072f7f4:
        didHitHead(this);
      }
    }
    else if (bVar30 != false) {
      setYVelocity(*(double *)(this + 0x618),iVar19);
      goto LAB_0072f7f4;
    }
LAB_0072f7fc:
    if (bVar7) {
      this_00 = *(GJBaseGameLayer **)(this + 0xc18);
      this[0x966] = (PlayerObject)0x1;
      goto joined_r0x0072f810;
    }
  }
  else {
    if ((dVar41 < dVar43) && (bVar10 = true, dVar41 - dVar45 < dVar43)) goto LAB_0072f2f4;
    if (((bVar15 == false) || (this[0x992] == (PlayerObject)0x0)) ||
       (this[0xb40] != (PlayerObject)0x0)) goto LAB_0072f49c;
    (**(code **)(*(long *)this + 0x528))((CCRect *)&local_18,DAT_007304f0,DAT_007304f0,this);
    cVar17 = cocos2d::CCRect::intersectsRect((CCRect *)local_38,(CCRect *)&local_18);
    if (cVar17 == '\0') {
LAB_00730398:
      PVar25 = this[0x997];
joined_r0x0072fe28:
      bVar10 = false;
      goto joined_r0x0072f2f0;
    }
LAB_0072f3e0:
    this_00 = *(GJBaseGameLayer **)(this + 0xc18);
joined_r0x0072f810:
    if (this_00 == (GJBaseGameLayer *)0x0) {
      cVar16 = '\x01';
      GameObject::destroyObject(this_02);
      goto LAB_0072f420;
    }
    GJBaseGameLayer::destroyObject(this_00,this_02);
  }
  cVar16 = '\x01';
LAB_0072f420:
  if (local_8 != *(long *)PTR___stack_chk_guard_0132a970) {
                    /* WARNING: Subroutine does not return */
    __stack_chk_fail(cVar16);
  }
  return;
}


/* END FUNCTION 0072ea78 */

/* SOURCE: Dropbox extraction part-00084.c */
/* ===== 00986820 spawnObject ===== */
/* ABI signature: undefined __thiscall spawnObject(GJBaseGameLayer * this, GameObject * param_1, double param_2, vector * param_3) */

/* GJBaseGameLayer::spawnObject(GameObject*, double, std::vector<int, std::allocator<int> > const&)
    */

void __thiscall
GJBaseGameLayer::spawnObject
          (GJBaseGameLayer *this,GameObject *param_1,double param_2,vector *param_3)

{
  char cVar1;
  undefined8 *local_40;
  long local_38;
  undefined8 local_30;
  undefined8 local_28;
  undefined4 local_20 [2];
  undefined8 local_18;
  undefined8 local_10;
  long local_8;
  
  local_8 = *(long *)PTR___stack_chk_guard_0132a970;
  if (this[0x3458] == (GJBaseGameLayer)0x0) {
    if (*(int *)(param_1 + 0x4d0) == 1) {
      if (((param_1[0x28a] == (GameObject)0x0) &&
          (((param_1[0x670] != (GameObject)0x0 ||
            (cVar1 = (**(code **)(*(long *)param_1 + 0x600))(param_1), cVar1 == '\0')) &&
           (param_1[0x5b1] != (GameObject)0x0)))) &&
         (cVar1 = GameObject::isSpawnableTrigger(param_1), cVar1 != '\0')) {
        if (*(long *)param_3 == *(long *)(param_3 + 8)) {
          (**(code **)(*(long *)param_1 + 0x5c0))(0,param_1);
          if (*(int *)(param_1 + 0x3f4) == 0x4f4) {
            SpawnTriggerGameObject::updateRemapKeys((SpawnTriggerGameObject *)param_1,param_3);
            *(double *)(param_1 + 0x758) = param_2;
          }
          (**(code **)(*(long *)param_1 + 0x500))(param_1,this,0,param_3);
        }
        else {
          local_30 = 0;
          local_28 = 0;
          local_20[0] = 0x3f800000;
          local_18 = 0;
          local_38 = FUN_00e146dc(local_20,10);
          if (local_38 == 1) {
            local_10 = 0;
            local_40 = &local_10;
          }
          else {
            local_40 = (undefined8 *)FUN_00956358();
          }
                    /* try { // try from 00986930 to 009869a7 has its CatchHandler @ 00986a30 */
          applyRemap(this,(EffectGameObject *)param_1,param_3,(unordered_map *)&local_40);
          (**(code **)(*(long *)param_1 + 0x5c0))(0,param_1);
          if (*(int *)(param_1 + 0x3f4) == 0x4f4) {
            SpawnTriggerGameObject::updateRemapKeys((SpawnTriggerGameObject *)param_1,param_3);
            *(double *)(param_1 + 0x758) = param_2;
          }
          (**(code **)(*(long *)param_1 + 0x500))(param_1,this,0,param_3);
          if (*(long *)param_3 != *(long *)(param_3 + 8)) {
            restoreRemap(this,(EffectGameObject *)param_1,(unordered_map *)&local_40);
          }
          std::
          _Hashtable<int,std::pair<int_const,int>,std::allocator<std::pair<int_const,int>>,std::__detail::_Select1st,std::equal_to<int>,std::hash<int>,std::__detail::_Mod_range_hashing,std::__detail::_Default_ranged_hash,std::__detail::_Prime_rehash_policy,std::__detail::_Hashtable_traits<false,false,true>>
          ::~_Hashtable((_Hashtable<int,std::pair<int_const,int>,std::allocator<std::pair<int_const,int>>,std::__detail::_Select1st,std::equal_to<int>,std::hash<int>,std::__detail::_Mod_range_hashing,std::__detail::_Default_ranged_hash,std::__detail::_Prime_rehash_policy,std::__detail::_Hashtable_traits<false,false,true>>
                         *)&local_40);
        }
      }
    }
    else {
      (**(code **)(*(long *)param_1 + 0x5e0))(param_1);
    }
  }
  if (local_8 != *(long *)PTR___stack_chk_guard_0132a970) {
                    /* WARNING: Subroutine does not return */
    __stack_chk_fail();
  }
  return;
}


/* END FUNCTION 00986820 */

/* SOURCE: Dropbox extraction part-00084.c */
/* ===== 00986a44 spawnObject ===== */
/* ABI signature: undefined __thiscall spawnObject(GJBaseGameLayer * this, GameObject * param_1, double param_2, vector * param_3) */

/* non-virtual thunk to GJBaseGameLayer::spawnObject(GameObject*, double, std::vector<int,
   std::allocator<int> > const&) */

void __thiscall
GJBaseGameLayer::spawnObject
          (GJBaseGameLayer *this,GameObject *param_1,double param_2,vector *param_3)

{
  spawnObject(this + -0x198,param_1,param_2,param_3);
  return;
}


/* END FUNCTION 00986a44 */

/* SOURCE: Dropbox extraction part-00084.c */
/* ===== 00987514 playerTouchedTrigger ===== */
/* ABI signature: undefined __thiscall playerTouchedTrigger(GJBaseGameLayer * this, PlayerObject * param_1, EffectGameObject * param_2) */

/* GJBaseGameLayer::playerTouchedTrigger(PlayerObject*, EffectGameObject*) */

void __thiscall
GJBaseGameLayer::playerTouchedTrigger
          (GJBaseGameLayer *this,PlayerObject *param_1,EffectGameObject *param_2)

{
  GJBaseGameLayer *pGVar1;
  bool bVar2;
  char cVar3;
  GJBaseGameLayer *pGVar4;
  GJBaseGameLayer *pGVar5;
  GJBaseGameLayer *pGVar6;
  undefined1 auVar7 [16];
  int local_28;
  int iStack_24;
  void *local_20;
  undefined8 local_18;
  undefined8 local_10;
  long local_8;
  
  local_8 = *(long *)PTR___stack_chk_guard_0132a970;
  if (*(int *)(param_2 + 0x3f4) == 0xe38) {
    (**(code **)(*(long *)param_2 + 0x710))(param_2,*(undefined4 *)(this + 0x3d0));
  }
  if (param_2[0x5b0] == (EffectGameObject)0x0) goto LAB_009876f4;
  iStack_24 = 0;
  if (param_2[0x6bc] == (EffectGameObject)0x0) {
    iStack_24 = *(int *)(param_1 + 900);
  }
  local_28 = *(int *)(param_2 + 900);
  pGVar1 = this + 0x4d8;
  pGVar4 = (GJBaseGameLayer *)
           std::
           _Rb_tree<std::pair<int,int>,std::pair<std::pair<int,int>const,int>,std::_Select1st<std::pair<std::pair<int,int>const,int>>,std::less<std::pair<int,int>>,std::allocator<std::pair<std::pair<int,int>const,int>>>
           ::find((_Rb_tree<std::pair<int,int>,std::pair<std::pair<int,int>const,int>,std::_Select1st<std::pair<std::pair<int,int>const,int>>,std::less<std::pair<int,int>>,std::allocator<std::pair<std::pair<int,int>const,int>>>
                   *)(this + 0x4d0),(pair *)&local_28);
  if (pGVar1 == pGVar4) {
    if (param_2[0x670] != (EffectGameObject)0x0) {
      GJEffectManager::removeTriggeredID(*(GJEffectManager **)(this + 0x9a8),local_28,iStack_24);
      goto LAB_00987598;
    }
  }
  else if (param_2[0x670] != (EffectGameObject)0x0) {
LAB_00987598:
    if (*(GJBaseGameLayer **)(this + 0x4e0) == (GJBaseGameLayer *)0x0) {
      pGVar4 = pGVar1;
LAB_009875ec:
      pGVar5 = operator_new(0x30);
      *(ulong *)(pGVar5 + 0x20) = CONCAT44(iStack_24,local_28);
      *(undefined4 *)(pGVar5 + 0x28) = 0;
      auVar7 = std::
               _Rb_tree<std::pair<int,int>,std::pair<std::pair<int,int>const,int>,std::_Select1st<std::pair<std::pair<int,int>const,int>>,std::less<std::pair<int,int>>,std::allocator<std::pair<std::pair<int,int>const,int>>>
               ::_M_get_insert_hint_unique_pos
                         ((_Rb_tree<std::pair<int,int>,std::pair<std::pair<int,int>const,int>,std::_Select1st<std::pair<std::pair<int,int>const,int>>,std::less<std::pair<int,int>>,std::allocator<std::pair<std::pair<int,int>const,int>>>
                           *)(this + 0x4d0),pGVar4);
      pGVar6 = auVar7._8_8_;
      pGVar4 = auVar7._0_8_;
      if (pGVar6 == (GJBaseGameLayer *)0x0) {
        operator_delete(pGVar5);
      }
      else {
        if ((pGVar4 == (GJBaseGameLayer *)0x0) && (pGVar1 != pGVar6)) {
          bVar2 = true;
          if ((*(int *)(pGVar6 + 0x20) <= *(int *)(pGVar5 + 0x20)) &&
             (bVar2 = false, *(int *)(pGVar5 + 0x20) <= *(int *)(pGVar6 + 0x20))) {
            bVar2 = *(int *)(pGVar5 + 0x24) < *(int *)(pGVar6 + 0x24);
          }
        }
        else {
          bVar2 = true;
        }
        FUN_00dfad74(bVar2,pGVar5,pGVar6,pGVar1);
        *(long *)(this + 0x4f8) = *(long *)(this + 0x4f8) + 1;
        pGVar4 = pGVar5;
      }
    }
    else {
      pGVar5 = *(GJBaseGameLayer **)(this + 0x4e0);
      pGVar4 = pGVar1;
      do {
        while ((pGVar6 = pGVar5, *(int *)(pGVar6 + 0x20) < local_28 ||
               ((*(int *)(pGVar6 + 0x20) <= local_28 && (*(int *)(pGVar6 + 0x24) < iStack_24))))) {
          pGVar5 = *(GJBaseGameLayer **)(pGVar6 + 0x18);
          if (*(GJBaseGameLayer **)(pGVar6 + 0x18) == (GJBaseGameLayer *)0x0) goto LAB_009875d4;
        }
        pGVar5 = *(GJBaseGameLayer **)(pGVar6 + 0x10);
        pGVar4 = pGVar6;
      } while (*(GJBaseGameLayer **)(pGVar6 + 0x10) != (GJBaseGameLayer *)0x0);
LAB_009875d4:
      if (((pGVar1 == pGVar4) || (local_28 < *(int *)(pGVar4 + 0x20))) ||
         ((local_28 <= *(int *)(pGVar4 + 0x20) && (iStack_24 < *(int *)(pGVar4 + 0x24)))))
      goto LAB_009875ec;
    }
    *(undefined4 *)(pGVar4 + 0x28) = *(undefined4 *)(this + 0x3d0);
  }
  cVar3 = GJEffectManager::hasBeenTriggered(*(GJEffectManager **)(this + 0x9a8),local_28,iStack_24);
  if (cVar3 == '\0') {
    GJEffectManager::storeTriggeredID(*(GJEffectManager **)(this + 0x9a8),local_28,iStack_24);
    if (*(int *)(param_2 + 0x3f4) == 0x4f4) {
      local_20 = (void *)0x0;
      local_18 = 0;
      local_10 = 0;
                    /* try { // try from 0098778c to 0098778f has its CatchHandler @ 009877c4 */
      SpawnTriggerGameObject::updateRemapKeys((SpawnTriggerGameObject *)param_2,(vector *)&local_20)
      ;
      if (local_20 != (void *)0x0) {
        operator_delete(local_20);
      }
    }
    (**(code **)(*(long *)param_2 + 0x500))(param_2,this,*(undefined4 *)(param_1 + 900),0);
  }
  (**(code **)(*(long *)param_2 + 0x5c0))(0,param_2);
LAB_009876f4:
  if (local_8 != *(long *)PTR___stack_chk_guard_0132a970) {
                    /* WARNING: Subroutine does not return */
    __stack_chk_fail();
  }
  return;
}


/* END FUNCTION 00987514 */

/* SOURCE: Dropbox extraction part-00084.c */
/* ===== 009877e0 playerTouchedObject ===== */
/* ABI signature: undefined __thiscall playerTouchedObject(GJBaseGameLayer * this, PlayerObject * param_1, GameObject * param_2) */

/* GJBaseGameLayer::playerTouchedObject(PlayerObject*, GameObject*) */

void __thiscall
GJBaseGameLayer::playerTouchedObject
          (GJBaseGameLayer *this,PlayerObject *param_1,GameObject *param_2)

{
  GJBaseGameLayer *pGVar1;
  int iVar2;
  int iVar3;
  bool bVar4;
  GJBaseGameLayer *pGVar5;
  GJBaseGameLayer *pGVar6;
  GJBaseGameLayer *pGVar7;
  undefined1 auVar8 [16];
  
  pGVar1 = this + 0x4d8;
  iVar2 = *(int *)(param_1 + 900);
  iVar3 = *(int *)(param_2 + 900);
  pGVar5 = *(GJBaseGameLayer **)(this + 0x4e0);
  pGVar7 = pGVar1;
  if (*(GJBaseGameLayer **)(this + 0x4e0) != (GJBaseGameLayer *)0x0) {
    do {
      while ((pGVar6 = pGVar5, *(int *)(pGVar6 + 0x20) < iVar3 ||
             ((*(int *)(pGVar6 + 0x20) <= iVar3 && (*(int *)(pGVar6 + 0x24) < iVar2))))) {
        pGVar5 = *(GJBaseGameLayer **)(pGVar6 + 0x18);
        if (*(GJBaseGameLayer **)(pGVar6 + 0x18) == (GJBaseGameLayer *)0x0) goto LAB_00987838;
      }
      pGVar5 = *(GJBaseGameLayer **)(pGVar6 + 0x10);
      pGVar7 = pGVar6;
    } while (*(GJBaseGameLayer **)(pGVar6 + 0x10) != (GJBaseGameLayer *)0x0);
LAB_00987838:
    if ((pGVar1 != pGVar7) && (*(int *)(pGVar7 + 0x20) <= iVar3)) {
      if (*(int *)(pGVar7 + 0x20) < iVar3) goto LAB_009878dc;
      if (*(int *)(pGVar7 + 0x24) <= iVar2) {
        *(undefined4 *)(pGVar7 + 0x28) = *(undefined4 *)(this + 0x3d0);
        return;
      }
    }
  }
  pGVar5 = operator_new(0x30);
  *(int *)(pGVar5 + 0x20) = iVar3;
  *(int *)(pGVar5 + 0x24) = iVar2;
  *(undefined4 *)(pGVar5 + 0x28) = 0;
  auVar8 = std::
           _Rb_tree<std::pair<int,int>,std::pair<std::pair<int,int>const,int>,std::_Select1st<std::pair<std::pair<int,int>const,int>>,std::less<std::pair<int,int>>,std::allocator<std::pair<std::pair<int,int>const,int>>>
           ::_M_get_insert_hint_unique_pos
                     ((_Rb_tree<std::pair<int,int>,std::pair<std::pair<int,int>const,int>,std::_Select1st<std::pair<std::pair<int,int>const,int>>,std::less<std::pair<int,int>>,std::allocator<std::pair<std::pair<int,int>const,int>>>
                       *)(this + 0x4d0),pGVar7,pGVar5 + 0x20);
  pGVar6 = auVar8._8_8_;
  pGVar7 = auVar8._0_8_;
  if (pGVar6 == (GJBaseGameLayer *)0x0) {
    operator_delete(pGVar5);
  }
  else {
    if ((pGVar7 == (GJBaseGameLayer *)0x0) && (pGVar1 != pGVar6)) {
      bVar4 = true;
      if ((*(int *)(pGVar6 + 0x20) <= *(int *)(pGVar5 + 0x20)) &&
         (bVar4 = false, *(int *)(pGVar5 + 0x20) <= *(int *)(pGVar6 + 0x20))) {
        bVar4 = *(int *)(pGVar5 + 0x24) < *(int *)(pGVar6 + 0x24);
      }
    }
    else {
      bVar4 = true;
    }
    FUN_00dfad74(bVar4,pGVar5,pGVar6,pGVar1);
    *(long *)(this + 0x4f8) = *(long *)(this + 0x4f8) + 1;
    pGVar7 = pGVar5;
  }
LAB_009878dc:
  *(undefined4 *)(pGVar7 + 0x28) = *(undefined4 *)(this + 0x3d0);
  return;
}


/* END FUNCTION 009877e0 */

/* SOURCE: Dropbox extraction part-00084.c */
/* ===== 0098a5d4 setupLevelStart ===== */
/* ABI signature: undefined __thiscall setupLevelStart(GJBaseGameLayer * this, LevelSettingsObject * param_1) */

/* GJBaseGameLayer::setupLevelStart(LevelSettingsObject*) */

void __thiscall GJBaseGameLayer::setupLevelStart(GJBaseGameLayer *this,LevelSettingsObject *param_1)

{
  GJBaseGameLayer GVar1;
  int iVar2;
  int iVar3;
  
  PlayerObject::flipGravity(*(PlayerObject **)(this + 0xdf8),(bool)param_1[0x171],true);
  PlayerObject::doReversePlayer(*(PlayerObject **)(this + 0xdf8),(bool)param_1[0x172]);
  PlayerObject::rotateGameplayOnly(*(PlayerObject **)(this + 0xdf8),(bool)param_1[0x153]);
  if (param_1[0x151] != (LevelSettingsObject)0x0) {
    toggleDualMode(this,(GameObject *)0x0,true,(PlayerObject *)0x0,true);
  }
  PlayerObject::togglePlayerScale(*(PlayerObject **)(this + 0xdf8),(bool)param_1[0x150],false);
  if (this[0x412] != (GJBaseGameLayer)0x0) {
    PlayerObject::togglePlayerScale(*(PlayerObject **)(this + 0xe00),(bool)param_1[0x150],false);
    PlayerObject::flipGravity
              (*(PlayerObject **)(this + 0xe00),
               (bool)(*(byte *)(*(long *)(this + 0xdf8) + 0x997) ^ 1),true);
    PlayerObject::doReversePlayer
              (*(PlayerObject **)(this + 0xe00),*(bool *)(*(long *)(this + 0xdf8) + 0x99a));
  }
  if ((param_1[0x155] == (LevelSettingsObject)0x0) && (this[0x310e] == (GJBaseGameLayer)0x0)) {
    iVar2 = *(int *)(param_1 + 0x148);
  }
  else {
    iVar2 = *(int *)(param_1 + 0x148);
    if ((iVar2 == 4) || (iVar2 == 7)) {
      *(undefined4 *)(param_1 + 0x148) = 0;
      iVar3 = 6;
      goto switchD_0098a6dc_default;
    }
  }
  iVar3 = 6;
  switch(iVar2) {
  case 1:
    iVar3 = 5;
    switchToFlyMode(this,*(PlayerObject **)(this + 0xdf8),(GameObject *)0x0,true,5);
    GVar1 = this[0x412];
    goto joined_r0x0098a890;
  case 2:
    iVar3 = 0x10;
    switchToRollMode((PlayerObject *)this,*(GameObject **)(this + 0xdf8),false);
    if (this[0x412] != (GJBaseGameLayer)0x0) {
      switchToRollMode((PlayerObject *)this,*(GameObject **)(this + 0xe00),false);
    }
    break;
  case 3:
    iVar3 = 0x13;
    switchToFlyMode(this,*(PlayerObject **)(this + 0xdf8),(GameObject *)0x0,true,0x13);
    GVar1 = this[0x412];
joined_r0x0098a890:
    if (GVar1 != (GJBaseGameLayer)0x0) {
LAB_0098a854:
      switchToFlyMode(this,*(PlayerObject **)(this + 0xe00),(GameObject *)0x0,true,iVar3);
    }
    break;
  case 4:
    iVar3 = 0x1a;
    switchToFlyMode(this,*(PlayerObject **)(this + 0xdf8),(GameObject *)0x0,true,0x1a);
    GVar1 = this[0x412];
    goto joined_r0x0098a918;
  case 5:
    iVar3 = 0x1b;
    switchToRobotMode((PlayerObject *)this,*(GameObject **)(this + 0xdf8),false);
    if (this[0x412] != (GJBaseGameLayer)0x0) {
      switchToRobotMode((PlayerObject *)this,*(GameObject **)(this + 0xe00),false);
    }
    break;
  case 6:
    iVar3 = 0x21;
    switchToSpiderMode((PlayerObject *)this,*(GameObject **)(this + 0xdf8),false);
    if (this[0x412] != (GJBaseGameLayer)0x0) {
      switchToSpiderMode((PlayerObject *)this,*(GameObject **)(this + 0xe00),false);
    }
    break;
  case 7:
    iVar3 = 0x29;
    switchToFlyMode(this,*(PlayerObject **)(this + 0xdf8),(GameObject *)0x0,true,0x29);
    GVar1 = this[0x412];
joined_r0x0098a918:
    if (GVar1 == (GJBaseGameLayer)0x0) break;
    goto LAB_0098a854;
  }
switchD_0098a6dc_default:
  updateDualGround((PlayerObject *)this,(int)*(undefined8 *)(this + 0xdf8),SUB41(iVar3,0),0.0);
  switch(*(undefined4 *)(param_1 + 0x14c)) {
  case 1:
    updateTimeMod(this,DAT_0098a920,true,false);
    return;
  case 2:
    updateTimeMod(this,DAT_0098a924,true,false);
    return;
  case 3:
    updateTimeMod(this,DAT_0098a928,true,false);
    return;
  case 4:
    updateTimeMod(this,DAT_0098a92c,true,false);
    return;
  default:
    return;
  }
}


/* END FUNCTION 0098a5d4 */

/* SOURCE: Dropbox extraction part-00084.c */
/* ===== 0098a930 resetLevelVariables ===== */
/* ABI signature: undefined __thiscall resetLevelVariables(GJBaseGameLayer * this) */

/* GJBaseGameLayer::resetLevelVariables() */

void __thiscall GJBaseGameLayer::resetLevelVariables(GJBaseGameLayer *this)

{
  _Rb_tree<int,std::pair<int_const,EnterEffectAnimValue>,std::_Select1st<std::pair<int_const,EnterEffectAnimValue>>,std::less<int>,std::allocator<std::pair<int_const,EnterEffectAnimValue>>>
  *p_Var1;
  uint uVar2;
  char cVar3;
  undefined1 uVar4;
  GJBaseGameLayer GVar5;
  undefined8 *puVar6;
  undefined *puVar7;
  long lVar8;
  GameManager *this_00;
  FMODAudioEngine *pFVar9;
  float *pfVar10;
  int iVar11;
  void *pvVar12;
  long lVar13;
  long lVar14;
  code *pcVar15;
  undefined1 uVar16;
  long *plVar17;
  void *pvVar18;
  int iVar19;
  int iVar20;
  _Rb_tree<int,std::pair<int_const,EnterEffectAnimValue>,std::_Select1st<std::pair<int_const,EnterEffectAnimValue>>,std::less<int>,std::allocator<std::pair<int_const,EnterEffectAnimValue>>>
  *p_Var21;
  long *plVar22;
  GJGroundLayer *pGVar23;
  _Rb_tree<int,std::pair<int_const,EnterEffectAnimValue>,std::_Select1st<std::pair<int_const,EnterEffectAnimValue>>,std::less<int>,std::allocator<std::pair<int_const,EnterEffectAnimValue>>>
  *p_Var24;
  ulong uVar25;
  _Rb_tree<int,std::pair<int_const,EnterEffectAnimValue>,std::_Select1st<std::pair<int_const,EnterEffectAnimValue>>,std::less<int>,std::allocator<std::pair<int_const,EnterEffectAnimValue>>>
  *p_Var26;
  ulong uVar27;
  ulong uVar28;
  int iVar29;
  float fVar30;
  CCPoint aCStack_10 [4];
  float local_c;
  long local_8;
  
  puVar7 = PTR___stack_chk_guard_0132a970;
  lVar8 = *(long *)(this + 0xe08);
  *(undefined4 *)(this + 0x894) = 0;
  local_8 = *(long *)puVar7;
  *(undefined4 *)(this + 0x87c) = *(undefined4 *)(lVar8 + 0x160);
  *(undefined4 *)(this + 0x880) = *(undefined4 *)(lVar8 + 0x164);
  *(undefined4 *)(this + 0x884) = *(undefined4 *)(lVar8 + 0x16c);
  this[0x888] = (GJBaseGameLayer)0x0;
  this[0x878] = (GJBaseGameLayer)0x0;
  pvVar18 = *(void **)(this + 0x5c0);
  while (pvVar18 != (void *)0x0) {
    std::
    _Rb_tree<std::pair<GJGameEvent,int>,std::pair<std::pair<GJGameEvent,int>const,int>,std::_Select1st<std::pair<std::pair<GJGameEvent,int>const,int>>,std::less<std::pair<GJGameEvent,int>>,std::allocator<std::pair<std::pair<GJGameEvent,int>const,int>>>
    ::_M_erase((_Rb_tree<std::pair<GJGameEvent,int>,std::pair<std::pair<GJGameEvent,int>const,int>,std::_Select1st<std::pair<std::pair<GJGameEvent,int>const,int>>,std::less<std::pair<GJGameEvent,int>>,std::allocator<std::pair<std::pair<GJGameEvent,int>const,int>>>
                *)(this + 0x5b0),*(_Rb_tree_node **)((long)pvVar18 + 0x18));
    pvVar12 = *(void **)((long)pvVar18 + 0x10);
    operator_delete(pvVar18);
    pvVar18 = pvVar12;
  }
  *(undefined8 *)(this + 0x5c0) = 0;
  *(GJBaseGameLayer **)(this + 0x5c8) = this + 0x5b8;
  *(GJBaseGameLayer **)(this + 0x5d0) = this + 0x5b8;
  *(undefined8 *)(this + 0x5d8) = 0;
  puVar6 = *(void **)(this + 0x980);
  while (puVar6 != (void *)0x0) {
    pvVar18 = (void *)*puVar6;
    operator_delete(puVar6);
    puVar6 = pvVar18;
  }
  memset(*(void **)(this + 0x970),0,*(long *)(this + 0x978) << 3);
  *(undefined8 *)(this + 0x980) = 0;
  *(undefined8 *)(this + 0x988) = 0;
  (**(code **)(*(long *)this + 0x560))(this);
  unlinkAllEvents(this);
  puVar7 = PTR__highestDeltaY_0132c270;
  *(undefined4 *)PTR__highestDeltaX_0132b610 = 0;
  *(undefined4 *)puVar7 = 0;
  GameManager::sharedState();
  GameManager::printGJLog();
  this_00 = (GameManager *)GameManager::sharedState();
  GameManager::clearGJLog(this_00);
  pFVar9 = (FMODAudioEngine *)FMODAudioEngine::sharedEngine();
  FMODAudioEngine::updateReverb(pFVar9,0,0);
  updateBGArtSpeed(this,DAT_0098b23c,DAT_0098b23c);
  updateMGArtSpeed(this,DAT_0098b240,0.5);
  this[0x8b2] = (GJBaseGameLayer)0x0;
  *(undefined8 *)(this + 0x8c0) = *(undefined8 *)(this + 0x8b8);
  clearActivatedAudioTriggers(this);
  removeTemporaryParticles(this);
  *(undefined4 *)(this + 0x88c) = 0;
  this[0x890] = (GJBaseGameLayer)0x0;
  updateSpecialLabels(this);
  lVar8 = *(long *)(this + 0xe08);
  this[0x3570] = (GJBaseGameLayer)0x0;
  if (lVar8 != 0) {
    lVar13 = *(long *)(this + 0x8a0);
    *(byte *)(*(long *)(this + 0x9a8) + 0x7d8) = *(byte *)(lVar8 + 0x1b0) ^ 1;
    this[0x8af] = *(GJBaseGameLayer *)(lVar8 + 0x1b8);
    if (((lVar13 != 0) && (*(int *)(lVar13 + 0x364) == 1)) &&
       ((this[0x310e] != (GJBaseGameLayer)0x0 ||
        (*(int *)(lVar13 + 0x148) - *(int *)(lVar13 + 0x14c) == 0x16)))) {
      this[0x8af] = (GJBaseGameLayer)0x1;
    }
    this[0x8b0] = *(GJBaseGameLayer *)(lVar8 + 0x1b9);
    cVar3 = *(char *)(lVar8 + 0x1b1);
    this[0x8b1] = *(GJBaseGameLayer *)(lVar8 + 0x1b3);
    lVar13 = *(long *)(this + 0xdf8);
    if ((cVar3 == '\0') && (this[0x310e] == (GJBaseGameLayer)0x0)) {
      lVar14 = *(long *)(this + 0xe00);
      *(undefined1 *)(lVar13 + 0xc38) = 1;
      uVar16 = 1;
    }
    else {
      lVar14 = *(long *)(this + 0xe00);
      uVar16 = 0;
      *(undefined1 *)(lVar13 + 0xc38) = 0;
    }
    uVar4 = *(undefined1 *)(lVar8 + 0x1b2);
    *(undefined1 *)(lVar14 + 0xc38) = uVar16;
    *(undefined1 *)(lVar13 + 0x549) = uVar4;
    uVar16 = *(undefined1 *)(lVar8 + 0x1ba);
    *(undefined1 *)(lVar14 + 0x549) = uVar4;
    GVar5 = this[0x8af];
    *(undefined1 *)(lVar13 + 0x54a) = uVar16;
    *(undefined1 *)(lVar14 + 0x54a) = uVar16;
    *(byte *)(lVar13 + 0xc3d) = (byte)GVar5 ^ 1;
    uVar16 = *(undefined1 *)(lVar8 + 0x1bc);
    *(byte *)(lVar14 + 0xc3d) = (byte)GVar5 ^ 1;
    *(undefined1 *)(lVar13 + 0xc3e) = uVar16;
    *(undefined1 *)(lVar14 + 0xc3e) = uVar16;
  }
  resetActiveEnterEffects(this);
  resetSongTriggerValues(this);
  puVar6 = *(void **)(this + 0x470);
  while (puVar6 != (void *)0x0) {
    pvVar18 = (void *)*puVar6;
    operator_delete(puVar6);
    puVar6 = pvVar18;
  }
  memset(*(void **)(this + 0x460),0,*(long *)(this + 0x468) << 3);
  *(undefined8 *)(this + 0x470) = 0;
  *(undefined8 *)(this + 0x478) = 0;
  puVar6 = *(void **)(this + 0x558);
  while (puVar6 != (void *)0x0) {
    pvVar18 = (void *)*puVar6;
    operator_delete(puVar6);
    puVar6 = pvVar18;
  }
  memset(*(void **)(this + 0x548),0,*(long *)(this + 0x550) << 3);
  *(undefined8 *)(this + 0x560) = 0;
  *(undefined8 *)(this + 0x558) = 0;
  *(undefined4 *)(this + 0x3d0) = 0;
  *(undefined4 *)(this + 0x3d8) = 0;
  *(undefined4 *)(this + 0x4b4) = 0;
  *(undefined4 *)(this + 0x3e0) = 0;
  *(undefined4 *)(this + 0x3e4) = 0;
  if (this[0x310e] == (GJBaseGameLayer)0x0) {
    *(undefined8 *)(this + 0x3350) = *(undefined8 *)(this + 0x3348);
  }
  PlayerObject::releaseAllButtons(*(PlayerObject **)(this + 0xdf8));
  PlayerObject::releaseAllButtons(*(PlayerObject **)(this + 0xe00));
  *(undefined8 *)(this + 0x32b0) = 0;
  this[0x32b9] = (GJBaseGameLayer)0x1;
  this[0x30ec] = (GJBaseGameLayer)0x0;
  GJEffectManager::resetEffects(*(GJEffectManager **)(this + 0x9a8));
  pvVar18 = *(void **)(this + 0x4e0);
  while (pvVar18 != (void *)0x0) {
    std::
    _Rb_tree<std::pair<int,int>,std::pair<std::pair<int,int>const,int>,std::_Select1st<std::pair<std::pair<int,int>const,int>>,std::less<std::pair<int,int>>,std::allocator<std::pair<std::pair<int,int>const,int>>>
    ::_M_erase((_Rb_tree<std::pair<int,int>,std::pair<std::pair<int,int>const,int>,std::_Select1st<std::pair<std::pair<int,int>const,int>>,std::less<std::pair<int,int>>,std::allocator<std::pair<std::pair<int,int>const,int>>>
                *)(this + 0x4d0),*(_Rb_tree_node **)((long)pvVar18 + 0x18));
    pvVar12 = *(void **)((long)pvVar18 + 0x10);
    operator_delete(pvVar18);
    pvVar18 = pvVar12;
  }
  *(undefined8 *)(this + 0x4e0) = 0;
  *(GJBaseGameLayer **)(this + 0x4e8) = this + 0x4d8;
  *(GJBaseGameLayer **)(this + 0x4f0) = this + 0x4d8;
  *(undefined8 *)(this + 0x4f8) = 0;
  if (*(ShaderLayer **)(this + 0x31d8) != (ShaderLayer *)0x0) {
    ShaderLayer::resetAllShaders(*(ShaderLayer **)(this + 0x31d8));
    updateShaderLayer(this,0.0);
  }
  resetGradientLayers(this);
  p_Var24 = *(_Rb_tree<int,std::pair<int_const,EnterEffectAnimValue>,std::_Select1st<std::pair<int_const,EnterEffectAnimValue>>,std::less<int>,std::allocator<std::pair<int_const,EnterEffectAnimValue>>>
              **)(this + 0x680);
  p_Var21 = *(_Rb_tree<int,std::pair<int_const,EnterEffectAnimValue>,std::_Select1st<std::pair<int_const,EnterEffectAnimValue>>,std::less<int>,std::allocator<std::pair<int_const,EnterEffectAnimValue>>>
              **)(this + 0x688);
  *(undefined8 *)(this + 0x740) = *(undefined8 *)(this + 0x738);
  *(undefined8 *)(this + 0x758) = *(undefined8 *)(this + 0x750);
  *(undefined8 *)(this + 0x770) = *(undefined8 *)(this + 0x768);
  for (p_Var1 = p_Var24; p_Var1 != p_Var21; p_Var1 = p_Var1 + 0x108) {
    if (*(void **)(p_Var1 + 0xe8) != (void *)0x0) {
      operator_delete(*(void **)(p_Var1 + 0xe8));
    }
    pvVar18 = *(void **)(p_Var1 + 0x10);
    while (pvVar18 != (void *)0x0) {
      std::
      _Rb_tree<int,std::pair<int_const,EnterEffectAnimValue>,std::_Select1st<std::pair<int_const,EnterEffectAnimValue>>,std::less<int>,std::allocator<std::pair<int_const,EnterEffectAnimValue>>>
      ::_M_erase(p_Var1,*(_Rb_tree_node **)((long)pvVar18 + 0x18));
      pvVar12 = *(void **)((long)pvVar18 + 0x10);
      operator_delete(pvVar18);
      pvVar18 = pvVar12;
    }
  }
  p_Var26 = *(_Rb_tree<int,std::pair<int_const,EnterEffectAnimValue>,std::_Select1st<std::pair<int_const,EnterEffectAnimValue>>,std::less<int>,std::allocator<std::pair<int_const,EnterEffectAnimValue>>>
              **)(this + 0x698);
  p_Var21 = *(_Rb_tree<int,std::pair<int_const,EnterEffectAnimValue>,std::_Select1st<std::pair<int_const,EnterEffectAnimValue>>,std::less<int>,std::allocator<std::pair<int_const,EnterEffectAnimValue>>>
              **)(this + 0x6a0);
  *(_Rb_tree<int,std::pair<int_const,EnterEffectAnimValue>,std::_Select1st<std::pair<int_const,EnterEffectAnimValue>>,std::less<int>,std::allocator<std::pair<int_const,EnterEffectAnimValue>>>
    **)(this + 0x688) = p_Var24;
  for (p_Var1 = p_Var26; p_Var1 != p_Var21; p_Var1 = p_Var1 + 0x108) {
    if (*(void **)(p_Var1 + 0xe8) != (void *)0x0) {
      operator_delete(*(void **)(p_Var1 + 0xe8));
    }
    pvVar18 = *(void **)(p_Var1 + 0x10);
    while (pvVar18 != (void *)0x0) {
      std::
      _Rb_tree<int,std::pair<int_const,EnterEffectAnimValue>,std::_Select1st<std::pair<int_const,EnterEffectAnimValue>>,std::less<int>,std::allocator<std::pair<int_const,EnterEffectAnimValue>>>
      ::_M_erase(p_Var1,*(_Rb_tree_node **)((long)pvVar18 + 0x18));
      pvVar12 = *(void **)((long)pvVar18 + 0x10);
      operator_delete(pvVar18);
      pvVar18 = pvVar12;
    }
  }
  p_Var24 = *(_Rb_tree<int,std::pair<int_const,EnterEffectAnimValue>,std::_Select1st<std::pair<int_const,EnterEffectAnimValue>>,std::less<int>,std::allocator<std::pair<int_const,EnterEffectAnimValue>>>
              **)(this + 0x6b0);
  p_Var21 = *(_Rb_tree<int,std::pair<int_const,EnterEffectAnimValue>,std::_Select1st<std::pair<int_const,EnterEffectAnimValue>>,std::less<int>,std::allocator<std::pair<int_const,EnterEffectAnimValue>>>
              **)(this + 0x6b8);
  *(_Rb_tree<int,std::pair<int_const,EnterEffectAnimValue>,std::_Select1st<std::pair<int_const,EnterEffectAnimValue>>,std::less<int>,std::allocator<std::pair<int_const,EnterEffectAnimValue>>>
    **)(this + 0x6a0) = p_Var26;
  for (p_Var1 = p_Var24; p_Var1 != p_Var21; p_Var1 = p_Var1 + 0x108) {
    if (*(void **)(p_Var1 + 0xe8) != (void *)0x0) {
      operator_delete(*(void **)(p_Var1 + 0xe8));
    }
    pvVar18 = *(void **)(p_Var1 + 0x10);
    while (pvVar18 != (void *)0x0) {
      std::
      _Rb_tree<int,std::pair<int_const,EnterEffectAnimValue>,std::_Select1st<std::pair<int_const,EnterEffectAnimValue>>,std::less<int>,std::allocator<std::pair<int_const,EnterEffectAnimValue>>>
      ::_M_erase(p_Var1,*(_Rb_tree_node **)((long)pvVar18 + 0x18));
      pvVar12 = *(void **)((long)pvVar18 + 0x10);
      operator_delete(pvVar18);
      pvVar18 = pvVar12;
    }
  }
  p_Var26 = *(_Rb_tree<int,std::pair<int_const,EnterEffectAnimValue>,std::_Select1st<std::pair<int_const,EnterEffectAnimValue>>,std::less<int>,std::allocator<std::pair<int_const,EnterEffectAnimValue>>>
              **)(this + 0x6c8);
  p_Var21 = *(_Rb_tree<int,std::pair<int_const,EnterEffectAnimValue>,std::_Select1st<std::pair<int_const,EnterEffectAnimValue>>,std::less<int>,std::allocator<std::pair<int_const,EnterEffectAnimValue>>>
              **)(this + 0x6d0);
  *(_Rb_tree<int,std::pair<int_const,EnterEffectAnimValue>,std::_Select1st<std::pair<int_const,EnterEffectAnimValue>>,std::less<int>,std::allocator<std::pair<int_const,EnterEffectAnimValue>>>
    **)(this + 0x6b8) = p_Var24;
  for (p_Var1 = p_Var26; p_Var1 != p_Var21; p_Var1 = p_Var1 + 0x108) {
    if (*(void **)(p_Var1 + 0xe8) != (void *)0x0) {
      operator_delete(*(void **)(p_Var1 + 0xe8));
    }
    pvVar18 = *(void **)(p_Var1 + 0x10);
    while (pvVar18 != (void *)0x0) {
      std::
      _Rb_tree<int,std::pair<int_const,EnterEffectAnimValue>,std::_Select1st<std::pair<int_const,EnterEffectAnimValue>>,std::less<int>,std::allocator<std::pair<int_const,EnterEffectAnimValue>>>
      ::_M_erase(p_Var1,*(_Rb_tree_node **)((long)pvVar18 + 0x18));
      pvVar12 = *(void **)((long)pvVar18 + 0x10);
      operator_delete(pvVar18);
      pvVar18 = pvVar12;
    }
  }
  p_Var24 = *(_Rb_tree<int,std::pair<int_const,EnterEffectAnimValue>,std::_Select1st<std::pair<int_const,EnterEffectAnimValue>>,std::less<int>,std::allocator<std::pair<int_const,EnterEffectAnimValue>>>
              **)(this + 0x6e0);
  p_Var21 = *(_Rb_tree<int,std::pair<int_const,EnterEffectAnimValue>,std::_Select1st<std::pair<int_const,EnterEffectAnimValue>>,std::less<int>,std::allocator<std::pair<int_const,EnterEffectAnimValue>>>
              **)(this + 0x6e8);
  *(_Rb_tree<int,std::pair<int_const,EnterEffectAnimValue>,std::_Select1st<std::pair<int_const,EnterEffectAnimValue>>,std::less<int>,std::allocator<std::pair<int_const,EnterEffectAnimValue>>>
    **)(this + 0x6d0) = p_Var26;
  for (p_Var1 = p_Var24; p_Var1 != p_Var21; p_Var1 = p_Var1 + 0x108) {
    if (*(void **)(p_Var1 + 0xe8) != (void *)0x0) {
      operator_delete(*(void **)(p_Var1 + 0xe8));
    }
    pvVar18 = *(void **)(p_Var1 + 0x10);
    while (pvVar18 != (void *)0x0) {
      std::
      _Rb_tree<int,std::pair<int_const,EnterEffectAnimValue>,std::_Select1st<std::pair<int_const,EnterEffectAnimValue>>,std::less<int>,std::allocator<std::pair<int_const,EnterEffectAnimValue>>>
      ::_M_erase(p_Var1,*(_Rb_tree_node **)((long)pvVar18 + 0x18));
      pvVar12 = *(void **)((long)pvVar18 + 0x10);
      operator_delete(pvVar18);
      pvVar18 = pvVar12;
    }
  }
  *(_Rb_tree<int,std::pair<int_const,EnterEffectAnimValue>,std::_Select1st<std::pair<int_const,EnterEffectAnimValue>>,std::less<int>,std::allocator<std::pair<int_const,EnterEffectAnimValue>>>
    **)(this + 0x6e8) = p_Var24;
  puVar6 = *(void **)(this + 0x708);
  while (puVar6 != (void *)0x0) {
    pvVar18 = (void *)*puVar6;
    operator_delete(puVar6);
    puVar6 = pvVar18;
  }
  memset(*(void **)(this + 0x6f8),0,*(long *)(this + 0x700) << 3);
  *(undefined8 *)(this + 0x708) = 0;
  *(undefined8 *)(this + 0x710) = 0;
  pcVar15 = *(code **)(*(long *)this + 0x588);
  this[0x3285] = (GJBaseGameLayer)0x1;
  (*pcVar15)(0x3f800000,this);
  updateMGOffsetY(this,0.0,0.0,0,0.0,-1,-1);
  plVar22 = *(long **)(this + 0x1048);
  pcVar15 = *(code **)(*plVar22 + 0xb8);
  pfVar10 = (float *)(**(code **)(*plVar22 + 0xc0))(plVar22);
  cocos2d::CCPoint::CCPoint(aCStack_10,*pfVar10,0.0);
  (*pcVar15)(plVar22,aCStack_10);
  resetCamera(this);
  pGVar23 = *(GJGroundLayer **)(this + 0x1058);
  lVar13 = *(long *)(this + 0x1060);
  lVar8 = *(long *)pGVar23;
  *(undefined4 *)(pGVar23 + 0x1cc) = 0;
  *(undefined4 *)(lVar13 + 0x1cc) = 0;
  fVar30 = (float)(**(code **)(lVar8 + 0x88))(pGVar23);
  GJGroundLayer::scaleGround(pGVar23,fVar30);
  pGVar23 = *(GJGroundLayer **)(this + 0x1060);
  fVar30 = (float)(**(code **)(*(long *)pGVar23 + 0x88))(pGVar23);
  GJGroundLayer::scaleGround(pGVar23,fVar30);
  GJGroundLayer::updateShadowXPos(*(GJGroundLayer **)(this + 0x1058),0.0,0.0);
  GJGroundLayer::updateShadows(*(GJGroundLayer **)(this + 0x1058));
  GJGroundLayer::updateShadowXPos(*(GJGroundLayer **)(this + 0x1060),0.0,0.0);
  GJGroundLayer::updateShadows(*(GJGroundLayer **)(this + 0x1060));
  togglePlayerStreakBlend(this,true,false);
  *(undefined4 *)(this + 0x4c8) = 0;
  *(undefined8 *)(this + 0x530) = 0;
  cocos2d::CCPoint::operator=((CCPoint *)(this + 0x538),(CCPoint *)&DAT_01342da8);
  *(undefined4 *)(this + 0x528) = 0;
  GJGroundLayer::toggleVisible02(*(GJGroundLayer **)(this + 0x1058),true);
  GJGroundLayer::toggleVisible02(*(GJGroundLayer **)(this + 0x1060),true);
  *(undefined4 *)(this + 0x414) = 0;
  GJGameState::stopTweenAction((GJGameState *)(this + 0x1a8),0x19);
  this[0x2a0] = (GJBaseGameLayer)0x0;
  *(undefined4 *)(this + 0x2f8) = 0;
  this[0x2fc] = (GJBaseGameLayer)0x0;
  *(undefined4 *)(this + 0x300) = 0;
  this[0x3292] = this[0x3291];
  this[0x32aa] = (GJBaseGameLayer)0x0;
  clearPickedUpItems(this);
  this[0x408] = (GJBaseGameLayer)0x0;
  this[0x410] = (GJBaseGameLayer)0x0;
  this[0x3284] = (GJBaseGameLayer)0x0;
  *(undefined4 *)(this + 0x40c) = 0;
  *(undefined4 *)(this + 0x3264) = 0x3f800000;
  cocos2d::CCNode::stopActionByTag((CCNode *)this,0xe);
  *(undefined8 *)(this + 0x3f0) = 0;
  *(undefined8 *)(this + 0x3f8) = 0;
  resetPlayer(this);
  resetSpawnChannelIndex(this);
  cocos2d::CCNode::stopAllActions(*(CCNode **)(this + 0x3258));
  (**(code **)(**(long **)(this + 0x3258) + 0x148))(*(long **)(this + 0x3258),0);
  cocos2d::CCDirector::sharedDirector();
  cocos2d::CCDirector::getWinSize();
  lVar8 = (**(code **)(**(long **)(this + 0xdf8) + 0xc0))(*(long **)(this + 0xdf8));
  *(float *)(this + 0x404) = (*(float *)(lVar8 + 4) - local_c) + DAT_0098b244;
  if (this[0x31e0] != (GJBaseGameLayer)0x0) {
    uVar2 = *(uint *)(this + 0x30fc);
    uVar28 = (ulong)uVar2;
    iVar29 = (int)(*(long *)(this + 0x3588) - *(long *)(this + 0x3580) >> 3);
    if (((int)uVar2 < iVar29) && (iVar20 = *(int *)(this + 0x3100), (int)uVar2 <= iVar20)) {
      uVar25 = -(ulong)(uVar2 >> 0x1f) & 0xfffffff800000000 | uVar28 << 3;
      plVar22 = *(long **)(*(long *)(this + 0x3580) + uVar25);
      if (plVar22 == (long *)0x0) goto LAB_0098b19c;
      do {
        uVar27 = (ulong)(plVar22[1] - *plVar22) >> 3;
        while( true ) {
          iVar19 = *(int *)(this + 0x3104);
          if ((iVar19 < (int)uVar27) && (iVar11 = *(int *)(this + 0x3108), iVar19 <= iVar11)) {
            lVar8 = (long)iVar19 << 3;
            lVar13 = (long)iVar19 << 2;
            while( true ) {
              plVar22 = *(long **)(*plVar22 + lVar8);
              if ((plVar22 != (long *)0x0) &&
                 (iVar20 = *(int *)(**(long **)(*(long *)(this + 0x3628) + uVar25) + lVar13),
                 0 < iVar20)) {
                lVar14 = 0;
                do {
                  plVar17 = *(long **)(*plVar22 + lVar14);
                  lVar14 = lVar14 + 8;
                  (**(code **)(*plVar17 + 0x510))(plVar17,1);
                } while (lVar14 != ((ulong)(iVar20 - 1) + 1) * 8);
                iVar11 = *(int *)(this + 0x3108);
              }
              iVar19 = iVar19 + 1;
              lVar8 = lVar8 + 8;
              lVar13 = lVar13 + 4;
              if ((iVar11 < iVar19) || ((int)uVar27 <= iVar19)) break;
              plVar22 = *(long **)(*(long *)(this + 0x3580) + uVar25);
            }
            iVar20 = *(int *)(this + 0x3100);
          }
          uVar2 = (int)uVar28 + 1;
          uVar28 = (ulong)uVar2;
          uVar25 = uVar25 + 8;
          if ((iVar20 < (int)uVar2) || (iVar29 <= (int)uVar2)) goto LAB_0098b1a4;
          plVar22 = *(long **)(*(long *)(this + 0x3580) + uVar25);
          if (plVar22 != (long *)0x0) break;
LAB_0098b19c:
          uVar27 = 0xffffffff;
        }
      } while( true );
    }
  }
LAB_0098b1a4:
  toggleDualMode(this,(GameObject *)0x0,false,(PlayerObject *)0x0,false);
  if (local_8 != *(long *)PTR___stack_chk_guard_0132a970) {
                    /* WARNING: Subroutine does not return */
    __stack_chk_fail();
  }
  return;
}


/* END FUNCTION 0098a930 */

/* SOURCE: Dropbox extraction part-00084.c */
/* ===== 0098b368 bumpPlayer ===== */
/* ABI signature: undefined __thiscall bumpPlayer(GJBaseGameLayer * this, PlayerObject * param_1, EffectGameObject * param_2) */

/* GJBaseGameLayer::bumpPlayer(PlayerObject*, EffectGameObject*) */

void __thiscall
GJBaseGameLayer::bumpPlayer(GJBaseGameLayer *this,PlayerObject *param_1,EffectGameObject *param_2)

{
  EffectGameObject EVar1;
  char cVar2;
  int iVar3;
  undefined4 uVar4;
  CCPoint *this_00;
  float fVar5;
  CCPoint aCStack_18 [8];
  CCPoint aCStack_10 [8];
  long local_8;
  
  local_8 = *(long *)PTR___stack_chk_guard_0132a970;
  cVar2 = canBeActivatedByPlayer(this,param_1,param_2);
  if (cVar2 != '\0') {
    this_00 = (CCPoint *)(**(code **)(*(long *)param_2 + 0xc0))(param_2);
    cocos2d::CCPoint::CCPoint(aCStack_10,0.0,-10.0);
    cocos2d::CCPoint::operator+(this_00,aCStack_10);
    cocos2d::CCPoint::operator=((CCPoint *)(param_1 + 0x9d8),aCStack_18);
    (**(code **)(*(long *)param_2 + 0x5f0))(param_2,param_1);
    iVar3 = (**(code **)(*(long *)param_2 + 0x6f8))(param_2);
    fVar5 = (float)getBumpMod(this,param_1,iVar3);
    EVar1 = param_2[0x6e4];
    *(EffectGameObject **)(param_1 + 0xa50) = param_2;
    if (EVar1 != (EffectGameObject)0x0) {
      PlayerObject::reversePlayer(param_1,param_2);
    }
    iVar3 = (**(code **)(*(long *)param_2 + 0x6f8))(param_2);
    PlayerObject::bumpPlayer(param_1,fVar5,iVar3,(bool)param_2[0x404],(GameObject *)param_2);
    iVar3 = (**(code **)(*(long *)param_2 + 0x6f8))(param_2);
    uVar4 = objectTypeToGameEvent(this,iVar3);
    gameEventTriggered(this,uVar4,0,0);
    gameEventTriggered(this,9,0,0);
  }
  if (local_8 != *(long *)PTR___stack_chk_guard_0132a970) {
                    /* WARNING: Subroutine does not return */
    __stack_chk_fail();
  }
  return;
}


/* END FUNCTION 0098b368 */

/* SOURCE: Dropbox extraction part-00084.c */
/* ===== 0098b4f0 gravBumpPlayer ===== */
/* ABI signature: undefined __thiscall gravBumpPlayer(GJBaseGameLayer * this, PlayerObject * param_1, EffectGameObject * param_2) */

/* GJBaseGameLayer::gravBumpPlayer(PlayerObject*, EffectGameObject*) */

void __thiscall
GJBaseGameLayer::gravBumpPlayer
          (GJBaseGameLayer *this,PlayerObject *param_1,EffectGameObject *param_2)

{
  EffectGameObject EVar1;
  byte bVar2;
  char cVar3;
  CCPoint *this_00;
  PlayerObject PVar4;
  CCPoint aCStack_18 [8];
  CCPoint aCStack_10 [8];
  long local_8;
  
  local_8 = *(long *)PTR___stack_chk_guard_0132a970;
  if (param_1[0x99b] == (PlayerObject)0x0) {
    bVar2 = GameObject::isFacingDown((GameObject *)param_2);
  }
  else {
    bVar2 = GameObject::isFacingLeft((GameObject *)param_2);
  }
  PVar4 = (PlayerObject)(bVar2 ^ 1);
  if ((param_1[0x997] != PVar4) &&
     (cVar3 = canBeActivatedByPlayer(this,param_1,param_2), cVar3 != '\0')) {
    if (param_2[0x6e4] == (EffectGameObject)0x0) {
      EVar1 = param_2[0x404];
    }
    else {
      PlayerObject::reversePlayer(param_1,param_2);
      EVar1 = param_2[0x404];
    }
    if (EVar1 == (EffectGameObject)0x0) {
      (**(code **)(*(long *)this + 0x598))(this,PVar4);
    }
    this_00 = (CCPoint *)(**(code **)(*(long *)param_2 + 0xc0))(param_2);
    cocos2d::CCPoint::CCPoint(aCStack_18,0.0,-10.0);
    cocos2d::CCPoint::operator+(this_00,aCStack_18);
    cocos2d::CCPoint::operator=((CCPoint *)(param_1 + 0x9d8),aCStack_10);
    (**(code **)(*(long *)param_2 + 0x5f0))(param_2,param_1);
    *(EffectGameObject **)(param_1 + 0xa50) = param_2;
    PlayerObject::propellPlayer(param_1,DAT_0098b688,(bool)param_2[0x404],10);
    flipGravity(this,param_1,(bool)PVar4,true);
    param_1[0x7c0] = (PlayerObject)0x1;
    gameEventTriggered(this,0x30,0,0);
  }
  if (local_8 != *(long *)PTR___stack_chk_guard_0132a970) {
                    /* WARNING: Subroutine does not return */
    __stack_chk_fail();
  }
  return;
}


/* END FUNCTION 0098b4f0 */

/* SOURCE: Dropbox extraction part-00084.c */
/* ===== 0098b68c playerTouchedRing ===== */
/* ABI signature: undefined __thiscall playerTouchedRing(GJBaseGameLayer * this, PlayerObject * param_1, RingObject * param_2) */

/* GJBaseGameLayer::playerTouchedRing(PlayerObject*, RingObject*) */

void __thiscall
GJBaseGameLayer::playerTouchedRing(GJBaseGameLayer *this,PlayerObject *param_1,RingObject *param_2)

{
  char cVar1;
  
  if (param_2[0x2f8] == (RingObject)0x0) {
    registerStateObject(this,(EffectGameObject *)param_2);
    gameEventTriggered(this,7,0,0);
  }
  PlayerObject::addToTouchedRings(param_1,param_2);
  (**(code **)(*(long *)param_2 + 0x710))(param_2,*(undefined4 *)(this + 0x3d0));
  cVar1 = PlayerObject::isFlying(param_1);
  if ((cVar1 == '\0') && (param_2[0x71c] == (RingObject)0x0)) {
    PlayerObject::ringJump(param_1,param_2,false);
    return;
  }
  return;
}


/* END FUNCTION 0098b68c */

/* SOURCE: Dropbox extraction part-00084.c */
/* ===== 0098b734 collisionCheckObjects ===== */
/* ABI signature: undefined __thiscall collisionCheckObjects(GJBaseGameLayer * this, PlayerObject * param_1, vector * param_2, int param_3, float param_4) */

/* GJBaseGameLayer::collisionCheckObjects(PlayerObject*, std::vector<GameObject*,
   std::allocator<GameObject*> >*, int, float) */

void __thiscall
GJBaseGameLayer::collisionCheckObjects
          (GJBaseGameLayer *this,PlayerObject *param_1,vector *param_2,int param_3,float param_4)

{
  char cVar1;
  GameObject GVar2;
  int iVar3;
  CCRect *this_00;
  CCRect *pCVar4;
  OBB2D *this_01;
  OBB2D *this_02;
  CCPoint *pCVar5;
  int iVar6;
  long *plVar7;
  long lVar8;
  long lVar9;
  float fVar10;
  float fVar11;
  float fVar12;
  float fVar13;
  float fVar14;
  GameObject *local_38;
  CCRect aCStack_30 [16];
  void *local_20;
  undefined8 local_18;
  undefined8 local_10;
  long local_8;
  
  local_8 = *(long *)PTR___stack_chk_guard_0132a970;
  this_00 = (CCRect *)(**(code **)(*(long *)param_1 + 0x520))(param_1);
  fVar10 = (float)cocos2d::CCRect::getMaxX(this_00);
  fVar11 = (float)cocos2d::CCRect::getMinX(this_00);
  fVar12 = (float)cocos2d::CCRect::getMaxY(this_00);
  fVar13 = (float)cocos2d::CCRect::getMinY(this_00);
  if (0 < param_3) {
    lVar9 = 0;
    do {
      local_38 = *(GameObject **)(*(long *)param_2 + lVar9);
      if (((*(int *)(local_38 + 0x388) == 7) || (local_38[0x28a] != (GameObject)0x0)) ||
         (local_38[0x3ba] != (GameObject)0x0)) goto switchD_0098b860_caseD_27;
      switch(*(int *)(local_38 + 0x388)) {
      case 0:
      case 0x15:
        iVar3 = *(int *)(this + 0x31f8);
        iVar6 = *(int *)(this + 0x31f4);
        if (iVar6 < iVar3) {
          *(GameObject **)(*(long *)(this + 0x3200) + (long)iVar6 * 8) = local_38;
        }
        else {
          plVar7 = *(long **)(this + 0x3208);
          if (plVar7 == *(long **)(this + 0x3210)) {
            std::vector<GameObject*,std::allocator<GameObject*>>::
            _M_emplace_back_aux<GameObject*const&>
                      ((vector<GameObject*,std::allocator<GameObject*>> *)(this + 0x3200),&local_38)
            ;
            iVar3 = *(int *)(this + 0x31f8);
            iVar6 = *(int *)(this + 0x31f4);
          }
          else {
            lVar8 = 0;
            if (plVar7 != (long *)0x0) {
              *plVar7 = (long)local_38;
              lVar8 = *(long *)(this + 0x3208);
            }
            *(long *)(this + 0x3208) = lVar8 + 8;
          }
          *(int *)(this + 0x31f8) = iVar3 + 1;
        }
        *(int *)(this + 0x31f4) = iVar6 + 1;
        break;
      default:
        cVar1 = (**(code **)(*(long *)local_38 + 0x5f8))(local_38,param_1);
        if (cVar1 != '\0') break;
        cocos2d::CCRect::CCRect(aCStack_30);
        iVar3 = (**(code **)(*(long *)local_38 + 0x6f8))(local_38);
        if (iVar3 == 0x19) {
          (**(code **)(*(long *)local_38 + 0x528))
                    ((CCRect *)&local_20,0x40000000,0x40000000,local_38);
          cocos2d::CCRect::operator=(aCStack_30,(CCRect *)&local_20);
        }
        else {
          pCVar4 = (CCRect *)(**(code **)(*(long *)local_38 + 0x520))(local_38);
          cocos2d::CCRect::operator=(aCStack_30,pCVar4);
        }
        if (*(float *)(local_38 + 0x374) <= 0.0) {
          fVar14 = (float)cocos2d::CCRect::getMinX(aCStack_30);
          if (((fVar14 <= fVar10) &&
              (fVar14 = (float)cocos2d::CCRect::getMaxX(aCStack_30), fVar11 <= fVar14)) &&
             ((fVar14 = (float)cocos2d::CCRect::getMinY(aCStack_30), fVar14 <= fVar12 &&
              (fVar14 = (float)cocos2d::CCRect::getMaxY(aCStack_30), fVar13 <= fVar14))))
          goto LAB_0098b9c0;
          break;
        }
        cVar1 = playerCircleCollision(this,param_1,local_38);
        if (cVar1 == '\0') break;
LAB_0098b9c0:
        if ((local_38[0x2e8] != (GameObject)0x0) &&
           ((*(char *)(*(long *)(this + 0xe08) + 0x1b7) == '\0' ||
            (*(float *)(local_38 + 0x374) <= 0.0)))) {
          this_01 = (OBB2D *)(**(code **)(*(long *)local_38 + 0x608))();
          (**(code **)(*(long *)param_1 + 0x610))(param_1);
          this_02 = (OBB2D *)(**(code **)(*(long *)param_1 + 0x608))(param_1);
          cVar1 = OBB2D::overlaps1Way(this_01,this_02);
          if ((cVar1 == '\0') || (cVar1 = OBB2D::overlaps1Way(this_02,this_01), cVar1 == '\0')) {
            iVar3 = (**(code **)(*(long *)local_38 + 0x6f8))(local_38);
            if (iVar3 == 0x19) {
              pCVar4 = (CCRect *)(**(code **)(*(long *)local_38 + 0x520))(local_38);
              cocos2d::CCRect::operator=(aCStack_30,pCVar4);
            }
            break;
          }
        }
        iVar3 = (**(code **)(*(long *)local_38 + 0x6f8))();
        if (iVar3 == 0x19) {
          pCVar4 = (CCRect *)(**(code **)(*(long *)local_38 + 0x520))(local_38);
          cocos2d::CCRect::operator=(aCStack_30,pCVar4);
        }
        cVar1 = canTouchObject(this,local_38);
        if (cVar1 == '\0') break;
        switch(*(undefined4 *)(local_38 + 0x388)) {
        case 3:
          GVar2 = (GameObject)canBeActivatedByPlayer(this,param_1,(EffectGameObject *)local_38);
          if (GVar2 != (GameObject)0x0) {
            if ((param_1[0x997] == (PlayerObject)0x0) && (local_38[0x404] == (GameObject)0x0)) {
              (**(code **)(*(long *)this + 0x598))(this,1);
            }
            pCVar5 = (CCPoint *)(**(code **)(*(long *)local_38 + 0xc0))();
            cocos2d::CCPoint::CCPoint((CCPoint *)&local_20,pCVar5);
            cocos2d::CCPoint::operator=((CCPoint *)(param_1 + 0x9d8),(CCPoint *)&local_20);
            *(GameObject **)(param_1 + 0xa50) = local_38;
            if (local_38[0x404] == (GameObject)0x0) {
              GVar2 = local_38[0x4fe];
            }
            flipGravity(this,param_1,true,(bool)GVar2);
            GameObject::playShineEffect(local_38);
            (**(code **)(*(long *)local_38 + 0x5f0))(local_38,param_1);
            gameEventTriggered(this,0x32,0,0);
          }
          break;
        case 4:
          GVar2 = (GameObject)canBeActivatedByPlayer(this,param_1,(EffectGameObject *)local_38);
          if (GVar2 != (GameObject)0x0) {
            if ((param_1[0x997] != (PlayerObject)0x0) && (local_38[0x404] == (GameObject)0x0)) {
              (**(code **)(*(long *)this + 0x598))(this,0);
            }
            pCVar5 = (CCPoint *)(**(code **)(*(long *)local_38 + 0xc0))();
            cocos2d::CCPoint::CCPoint((CCPoint *)&local_20,pCVar5);
            cocos2d::CCPoint::operator=((CCPoint *)(param_1 + 0x9d8),(CCPoint *)&local_20);
            *(GameObject **)(param_1 + 0xa50) = local_38;
            if (local_38[0x404] == (GameObject)0x0) {
              GVar2 = local_38[0x4fe];
            }
            flipGravity(this,param_1,false,(bool)GVar2);
            GameObject::playShineEffect(local_38);
            (**(code **)(*(long *)local_38 + 0x5f0))(local_38,param_1);
            gameEventTriggered(this,0x33,0,0);
          }
          break;
        case 5:
          cVar1 = canBeActivatedByPlayer(this,param_1,(EffectGameObject *)local_38);
          if (cVar1 != '\0') {
            playerWillSwitchMode(this,param_1,local_38);
            iVar3 = 5;
LAB_0098bd24:
            switchToFlyMode(this,param_1,local_38,false,iVar3);
LAB_0098bd28:
            GameObject::playShineEffect(local_38);
            (**(code **)(*(long *)local_38 + 0x5f0))(local_38,param_1);
          }
          break;
        case 6:
          cVar1 = canBeActivatedByPlayer(this,param_1,(EffectGameObject *)local_38);
          if (cVar1 != '\0') {
            playerWillSwitchMode(this,param_1,local_38);
            pCVar5 = (CCPoint *)(**(code **)(*(long *)local_38 + 0xc0))(local_38);
            cocos2d::CCPoint::CCPoint((CCPoint *)&local_20,pCVar5);
            cocos2d::CCPoint::operator=((CCPoint *)(param_1 + 0x9d8),(CCPoint *)&local_20);
            *(GameObject **)(param_1 + 0xa50) = local_38;
            PlayerObject::switchedToMode(param_1,6);
            PlayerObject::modeDidChange(param_1);
            goto LAB_0098bd28;
          }
          break;
        case 8:
        case 9:
        case 0x22:
        case 0x2c:
          bumpPlayer(this,param_1,(EffectGameObject *)local_38);
          break;
        case 10:
          gravBumpPlayer(this,param_1,(EffectGameObject *)local_38);
          break;
        case 0xb:
        case 0xc:
        case 0xd:
        case 0x1d:
        case 0x20:
        case 0x23:
        case 0x24:
        case 0x25:
        case 0x26:
        case 0x2b:
          playerTouchedRing(this,param_1,(RingObject *)local_38);
          break;
        case 0xe:
          if ((this[0x310c] == (GJBaseGameLayer)0x0) &&
             (cVar1 = canBeActivatedByPlayer(this,param_1,(EffectGameObject *)local_38),
             cVar1 != '\0')) {
            pCVar5 = (CCPoint *)(**(code **)(*(long *)local_38 + 0xc0))(local_38);
            cocos2d::CCPoint::CCPoint((CCPoint *)&local_20,pCVar5);
            cocos2d::CCPoint::operator=((CCPoint *)(param_1 + 0x9d8),(CCPoint *)&local_20);
            *(GameObject **)(param_1 + 0xa50) = local_38;
            toggleFlipped(this,true,(bool)local_38[0x404]);
            GameObject::playShineEffect(local_38);
            (**(code **)(*(long *)local_38 + 0x5c0))(0,local_38);
            gameEventTriggered(this,0x35,0,0);
          }
          break;
        case 0xf:
          if ((this[0x310c] == (GJBaseGameLayer)0x0) &&
             (cVar1 = canBeActivatedByPlayer(this,param_1,(EffectGameObject *)local_38),
             cVar1 != '\0')) {
            pCVar5 = (CCPoint *)(**(code **)(*(long *)local_38 + 0xc0))(local_38);
            cocos2d::CCPoint::CCPoint((CCPoint *)&local_20,pCVar5);
            cocos2d::CCPoint::operator=((CCPoint *)(param_1 + 0x9d8),(CCPoint *)&local_20);
            *(GameObject **)(param_1 + 0xa50) = local_38;
            toggleFlipped(this,false,(bool)local_38[0x404]);
            GameObject::playShineEffect(local_38);
            (**(code **)(*(long *)local_38 + 0x5c0))(0,local_38);
            gameEventTriggered(this,0x36,0,0);
          }
          break;
        case 0x10:
          cVar1 = canBeActivatedByPlayer(this,param_1,(EffectGameObject *)local_38);
          if (cVar1 != '\0') {
            playerWillSwitchMode(this,param_1,local_38);
            switchToRollMode((PlayerObject *)this,(GameObject *)param_1,SUB81(local_38,0));
            goto LAB_0098bd28;
          }
          break;
        case 0x11:
          cVar1 = canBeActivatedByPlayer(this,param_1,(EffectGameObject *)local_38);
          if (cVar1 != '\0') {
            pCVar5 = (CCPoint *)(**(code **)(*(long *)local_38 + 0xc0))(local_38);
            cocos2d::CCPoint::CCPoint((CCPoint *)&local_20,pCVar5);
            cocos2d::CCPoint::operator=((CCPoint *)(param_1 + 0x9d8),(CCPoint *)&local_20);
            *(GameObject **)(param_1 + 0xa50) = local_38;
            PlayerObject::togglePlayerScale(param_1,false,(bool)local_38[0x404]);
            GameObject::playShineEffect(local_38);
            (**(code **)(*(long *)local_38 + 0x5f0))(local_38,param_1);
            gameEventTriggered(this,0x37,0,0);
          }
          break;
        case 0x12:
          cVar1 = canBeActivatedByPlayer(this,param_1,(EffectGameObject *)local_38);
          if (cVar1 != '\0') {
            pCVar5 = (CCPoint *)(**(code **)(*(long *)local_38 + 0xc0))(local_38);
            cocos2d::CCPoint::CCPoint((CCPoint *)&local_20,pCVar5);
            cocos2d::CCPoint::operator=((CCPoint *)(param_1 + 0x9d8),(CCPoint *)&local_20);
            *(GameObject **)(param_1 + 0xa50) = local_38;
            PlayerObject::togglePlayerScale(param_1,true,(bool)local_38[0x404]);
            GameObject::playShineEffect(local_38);
            (**(code **)(*(long *)local_38 + 0x5f0))(local_38,param_1);
            gameEventTriggered(this,0x38,0,0);
          }
          break;
        case 0x13:
          cVar1 = canBeActivatedByPlayer(this,param_1,(EffectGameObject *)local_38);
          if (cVar1 != '\0') {
            playerWillSwitchMode(this,param_1,local_38);
            iVar3 = 0x13;
            goto LAB_0098bd24;
          }
          break;
        case 0x14:
        case 0x2d:
          playerTouchedTrigger(this,param_1,(EffectGameObject *)local_38);
          break;
        case 0x16:
          if (this[0x3250] == (GJBaseGameLayer)0x0) {
            (**(code **)(*(long *)local_38 + 0x500))(local_38,this,*(undefined4 *)(param_1 + 900),0)
            ;
            (**(code **)(*(long *)local_38 + 0x5c0))(0,local_38);
            destroyObject(this,local_38);
            cVar1 = hasUniqueCoin(this,(EffectGameObject *)local_38);
            if (cVar1 == '\0') {
              pickupItem(this,(EffectGameObject *)local_38);
            }
            gameEventTriggered(this,0x3e,0,0);
          }
          break;
        case 0x17:
          cVar1 = canBeActivatedByPlayer(this,param_1,(EffectGameObject *)local_38);
          if (cVar1 != '\0') {
            pCVar5 = (CCPoint *)(**(code **)(*(long *)local_38 + 0xc0))(local_38);
            cocos2d::CCPoint::CCPoint((CCPoint *)&local_20,pCVar5);
            cocos2d::CCPoint::operator=((CCPoint *)(param_1 + 0x9d8),(CCPoint *)&local_20);
            *(GameObject **)(param_1 + 0xa50) = local_38;
            *(undefined1 *)(*(long *)(this + 0xe00) + 0xa78) = 1;
            toggleDualMode(this,local_38,true,param_1,false);
            *(undefined1 *)(*(long *)(this + 0xe00) + 0xa78) = 0;
            GameObject::playShineEffect(local_38);
            (**(code **)(*(long *)local_38 + 0x5c0))(0,local_38);
            gameEventTriggered(this,0x39,0,0);
          }
          break;
        case 0x18:
          cVar1 = canBeActivatedByPlayer(this,param_1,(EffectGameObject *)local_38);
          if (cVar1 != '\0') {
            pCVar5 = (CCPoint *)(**(code **)(*(long *)local_38 + 0xc0))(local_38);
            cocos2d::CCPoint::CCPoint((CCPoint *)&local_20,pCVar5);
            cocos2d::CCPoint::operator=((CCPoint *)(param_1 + 0x9d8),(CCPoint *)&local_20);
            *(GameObject **)(param_1 + 0xa50) = local_38;
            toggleDualMode(this,local_38,false,param_1,false);
            GameObject::playShineEffect(local_38);
            (**(code **)(*(long *)local_38 + 0x5c0))(0,local_38);
            gameEventTriggered(this,0x3a,0,0);
          }
          break;
        case 0x19:
          PlayerObject::collidedWithSlope(param_1,param_4,local_38,false);
          goto LAB_0098bbb8;
        case 0x1a:
          if ((this[0x310e] == (GJBaseGameLayer)0x0) &&
             (cVar1 = canBeActivatedByPlayer(this,param_1,(EffectGameObject *)local_38),
             cVar1 != '\0')) {
            playerWillSwitchMode(this,param_1,local_38);
            iVar3 = 0x1a;
            goto LAB_0098bd24;
          }
          break;
        case 0x1b:
          cVar1 = canBeActivatedByPlayer(this,param_1,(EffectGameObject *)local_38);
          if (cVar1 != '\0') {
            playerWillSwitchMode(this,param_1,local_38);
            switchToRobotMode((PlayerObject *)this,(GameObject *)param_1,SUB81(local_38,0));
            goto LAB_0098bd28;
          }
          break;
        case 0x1c:
          cVar1 = canBeActivatedByPlayer(this,param_1,(EffectGameObject *)local_38);
          if (cVar1 != '\0') {
            gameEventTriggered(this,0x3b,0,0);
            teleportPlayer(this,(TeleportPortalObject *)local_38,param_1);
            goto LAB_0098bbb8;
          }
          break;
        case 0x1e:
          cVar1 = GJEffectManager::hasBeenTriggered
                            (*(GJEffectManager **)(this + 0x9a8),*(int *)(local_38 + 900),0);
          if (cVar1 == '\0') {
            GJEffectManager::storeTriggeredID
                      (*(GJEffectManager **)(this + 0x9a8),*(int *)(local_38 + 900),0);
            if (*(int *)(local_38 + 0x3f4) == 0x4f4) {
              local_20 = (void *)0x0;
              local_18 = 0;
              local_10 = 0;
                    /* try { // try from 0098bf10 to 0098bf13 has its CatchHandler @ 0098bf28 */
              SpawnTriggerGameObject::updateRemapKeys
                        ((SpawnTriggerGameObject *)local_38,(vector *)&local_20);
              if (local_20 != (void *)0x0) {
                operator_delete(local_20);
              }
            }
            (**(code **)(*(long *)local_38 + 0x500))(local_38,this,*(undefined4 *)(param_1 + 900),0)
            ;
            gameEventTriggered(this,0x3f,0,0);
          }
LAB_0098bdc0:
          (**(code **)(*(long *)local_38 + 0x5c0))(0,local_38);
          destroyObject(this,local_38);
          break;
        case 0x1f:
          if (this[0x3250] == (GJBaseGameLayer)0x0) {
            cVar1 = GJEffectManager::hasBeenTriggered
                              (*(GJEffectManager **)(this + 0x9a8),*(int *)(local_38 + 900),0);
            if (cVar1 == '\0') {
              GJEffectManager::storeTriggeredID
                        (*(GJEffectManager **)(this + 0x9a8),*(int *)(local_38 + 900),0);
              (**(code **)(*(long *)local_38 + 0x500))
                        (local_38,this,*(undefined4 *)(param_1 + 900),0);
              cVar1 = hasUniqueCoin(this,(EffectGameObject *)local_38);
              if (cVar1 == '\0') {
                pickupItem(this,(EffectGameObject *)local_38);
              }
              gameEventTriggered(this,0x3e,0,0);
            }
            goto LAB_0098bdc0;
          }
          break;
        case 0x21:
          cVar1 = canBeActivatedByPlayer(this,param_1,(EffectGameObject *)local_38);
          if (cVar1 != '\0') {
            playerWillSwitchMode(this,param_1,local_38);
            switchToSpiderMode((PlayerObject *)this,(GameObject *)param_1,SUB81(local_38,0));
            goto LAB_0098bd28;
          }
          break;
        case 0x28:
          PlayerObject::touchedObject(param_1,local_38);
          break;
        case 0x29:
          if ((this[0x310e] == (GJBaseGameLayer)0x0) &&
             (cVar1 = canBeActivatedByPlayer(this,param_1,(EffectGameObject *)local_38),
             cVar1 != '\0')) {
            playerWillSwitchMode(this,param_1,local_38);
            iVar3 = 0x29;
            goto LAB_0098bd24;
          }
          break;
        case 0x2a:
          GVar2 = (GameObject)canBeActivatedByPlayer(this,param_1,(EffectGameObject *)local_38);
          if (GVar2 != (GameObject)0x0) {
            if (local_38[0x404] == (GameObject)0x0) {
              (**(code **)(*(long *)this + 0x598))(this,(byte)param_1[0x997] ^ 1);
            }
            pCVar5 = (CCPoint *)(**(code **)(*(long *)local_38 + 0xc0))();
            cocos2d::CCPoint::CCPoint((CCPoint *)&local_20,pCVar5);
            cocos2d::CCPoint::operator=((CCPoint *)(param_1 + 0x9d8),(CCPoint *)&local_20);
            *(GameObject **)(param_1 + 0xa50) = local_38;
            if (local_38[0x404] == (GameObject)0x0) {
              GVar2 = local_38[0x4fe];
            }
            flipGravity(this,param_1,(bool)((byte)param_1[0x997] ^ 1),(bool)GVar2);
            GameObject::playShineEffect(local_38);
            (**(code **)(*(long *)local_38 + 0x5f0))(local_38,param_1);
            gameEventTriggered(this,0x34,0,0);
          }
          break;
        case 0x2e:
          playerTouchedRing(this,param_1,(RingObject *)local_38);
LAB_0098bbb8:
          pCVar4 = (CCRect *)(**(code **)(*(long *)param_1 + 0x520))(param_1);
          cocos2d::CCRect::operator=(this_00,pCVar4);
          fVar10 = (float)cocos2d::CCRect::getMaxX(this_00);
          fVar11 = (float)cocos2d::CCRect::getMinX(this_00);
          fVar12 = (float)cocos2d::CCRect::getMaxY(this_00);
          fVar13 = (float)cocos2d::CCRect::getMinY(this_00);
        }
        break;
      case 2:
      case 0x2f:
        iVar3 = *(int *)(this + 0x321c);
        iVar6 = *(int *)(this + 0x3218);
        if (iVar6 < iVar3) {
          *(GameObject **)(*(long *)(this + 0x3220) + (long)iVar6 * 8) = local_38;
        }
        else {
          plVar7 = *(long **)(this + 0x3228);
          if (plVar7 == *(long **)(this + 0x3230)) {
            std::vector<GameObject*,std::allocator<GameObject*>>::
            _M_emplace_back_aux<GameObject*const&>
                      ((vector<GameObject*,std::allocator<GameObject*>> *)(this + 0x3220),&local_38)
            ;
            iVar3 = *(int *)(this + 0x321c);
            iVar6 = *(int *)(this + 0x3218);
          }
          else {
            lVar8 = 0;
            if (plVar7 != (long *)0x0) {
              *plVar7 = (long)local_38;
              lVar8 = *(long *)(this + 0x3228);
            }
            *(long *)(this + 0x3228) = lVar8 + 8;
          }
          *(int *)(this + 0x321c) = iVar3 + 1;
        }
        *(int *)(this + 0x3218) = iVar6 + 1;
        break;
      case 0x27:
        break;
      }
switchD_0098b860_caseD_27:
      lVar9 = lVar9 + 8;
    } while (lVar9 != ((ulong)(param_3 - 1) + 1) * 8);
  }
  if (local_8 != *(long *)PTR___stack_chk_guard_0132a970) {
                    /* WARNING: Subroutine does not return */
    __stack_chk_fail();
  }
  return;
}


/* END FUNCTION 0098b734 */

/* SOURCE: Dropbox extraction part-00084.c */
/* ===== 0098c758 handleButton ===== */
/* ABI signature: undefined __thiscall handleButton(GJBaseGameLayer * this, bool param_1, int param_2, bool param_3) */

/* GJBaseGameLayer::handleButton(bool, int, bool) */

void __thiscall
GJBaseGameLayer::handleButton(GJBaseGameLayer *this,bool param_1,int param_2,bool param_3)

{
  int iVar1;
  GJBaseGameLayer GVar2;
  GJBaseGameLayer GVar3;
  char cVar4;
  char cVar5;
  GameManager *this_00;
  undefined4 uVar6;
  
  GVar2 = *(GJBaseGameLayer *)(*(long *)(this + 0xe08) + 0x154);
  if ((this[0x310e] == (GJBaseGameLayer)0x0) && (this[0x31f0] == (GJBaseGameLayer)0x0)) {
    this_00 = (GameManager *)GameManager::sharedState();
    cVar4 = GameManager::getGameVariable(this_00,"0010");
    GVar3 = (GJBaseGameLayer)!param_3;
    if (cVar4 == '\0') {
      GVar3 = (GJBaseGameLayer)param_3;
    }
    param_3 = (bool)GVar3;
  }
  GVar3 = (GJBaseGameLayer)GJEffectManager::hasActiveDualTouch(*(GJEffectManager **)(this + 0x9a8));
  if (param_1) {
    this[0x30ec] = GVar3;
LAB_0098c7b4:
    if (param_3 < (byte)GVar3) goto LAB_0098c7d4;
  }
  else if (this[0x30ec] != (GJBaseGameLayer)0x0) goto LAB_0098c7b4;
  if ((param_3 < (byte)GVar2) || (cVar4 = isButtonAllowed(this,param_1,param_2,true), cVar4 == '\0')
     ) {
    if ((this[0x30ec] != (GJBaseGameLayer)0x0) ||
       (((this[0x412] == (GJBaseGameLayer)0x0 || (((byte)GVar2 ^ 1) < param_3)) ||
        (cVar4 = isButtonAllowed(this,param_1,param_2,false), cVar4 == '\0')))) goto LAB_0098c7d4;
LAB_0098c960:
    GVar3 = GVar2;
    if (param_1) {
      cVar4 = PlayerObject::pushButton();
      if (cVar4 == '\0') goto LAB_0098c7d4;
      goto LAB_0098c8b8;
    }
    cVar4 = PlayerObject::releaseButton(*(PlayerObject **)(this + 0xe00),param_2);
    if (cVar4 == '\0') goto LAB_0098c7d4;
LAB_0098c99c:
    if (2 < param_2 - 1U) goto LAB_0098c7d4;
    iVar1 = *(int *)(&DAT_00fed690 + (ulong)(param_2 - 1U) * 4);
  }
  else {
    if (param_1) {
      cVar4 = PlayerObject::pushButton(*(PlayerObject **)(this + 0xdf8),param_2);
    }
    else {
      cVar4 = PlayerObject::releaseButton();
    }
    if (((this[0x30ec] == (GJBaseGameLayer)0x0) && (this[0x412] != (GJBaseGameLayer)0x0)) &&
       ((param_3 <= ((byte)GVar2 ^ 1) &&
        (cVar5 = isButtonAllowed(this,param_1,param_2,false), cVar5 != '\0')))) goto LAB_0098c960;
    if (cVar4 == '\0') goto LAB_0098c7d4;
    GVar3 = (GJBaseGameLayer)0x0;
    if (!param_1) goto LAB_0098c99c;
LAB_0098c8b8:
    if (2 < param_2 - 1U) goto LAB_0098c7d4;
    iVar1 = *(int *)(&DAT_00fed680 + (ulong)(param_2 - 1U) * 4);
  }
  if (iVar1 != 0) {
    uVar6 = 2;
    if (GVar3 == (GJBaseGameLayer)0x0) {
      uVar6 = 1;
    }
    gameEventTriggered(this,iVar1,0,uVar6);
  }
LAB_0098c7d4:
  if (*(char *)(*(long *)(this + 0xdf8) + 0x998) == '\0') {
    GJEffectManager::playerButton(*(GJEffectManager **)(this + 0x9a8),param_1,param_3);
  }
  if (this[0x31f0] == (GJBaseGameLayer)0x0) {
    recordAction(this,param_2,param_1,(bool)((byte)GVar2 & (param_3 ^ 1U)));
  }
  if (param_1) {
    *(int *)(this + 0x30f0) = *(int *)(this + 0x30f0) + 1;
    *(int *)(this + 0x356c) = *(int *)(this + 0x356c) + 1;
    if (param_2 == 1) {
      this[0x30f8] = (GJBaseGameLayer)0x1;
    }
  }
  return;
}


/* END FUNCTION 0098c758 */

/* SOURCE: Dropbox extraction part-00084.c */
/* ===== 0098c9bc processQueuedButtons ===== */
/* ABI signature: undefined __thiscall processQueuedButtons(GJBaseGameLayer * this, float param_1, bool param_2) */

/* GJBaseGameLayer::processQueuedButtons(float, bool) */

void __thiscall
GJBaseGameLayer::processQueuedButtons(GJBaseGameLayer *this,float param_1,bool param_2)

{
  int *__src;
  long lVar1;
  int *piVar2;
  int *__dest;
  
  __dest = *(int **)(this + 0x3348);
  lVar1 = *(long *)(this + 0x3350) - (long)__dest;
  while (((lVar1 >> 3) * -0x5555555555555555 != 0 &&
         ((param_2 || (*(double *)(__dest + 4) < (double)param_1 + *(double *)(this + 0x3770)))))) {
    handleButton(this,SUB41(__dest[1],0),*__dest,(bool)(*(byte *)((long)__dest + 5) ^ 1));
    __dest = *(int **)(this + 0x3348);
    piVar2 = *(int **)(this + 0x3350);
    __src = __dest + 6;
    if ((__src != piVar2) && (((long)piVar2 - (long)__src >> 3) * -0x5555555555555555 != 0)) {
      memmove(__dest,__src,(long)piVar2 - (long)__src);
      __dest = *(int **)(this + 0x3348);
      piVar2 = *(int **)(this + 0x3350);
    }
    *(int **)(this + 0x3350) = piVar2 + -6;
    lVar1 = (long)(piVar2 + -6) - (long)__dest;
  }
  return;
}


/* END FUNCTION 0098c9bc */

/* SOURCE: Dropbox extraction part-00084.c */
/* ===== 0098caa0 processCommands ===== */
/* ABI signature: undefined __thiscall processCommands(GJBaseGameLayer * this, float param_1, bool param_2, bool param_3) */

/* GJBaseGameLayer::processCommands(float, bool, bool) */

void __thiscall
GJBaseGameLayer::processCommands(GJBaseGameLayer *this,float param_1,bool param_2,bool param_3)

{
  uint uVar1;
  GJBaseGameLayer GVar2;
  long lVar3;
  int iVar4;
  long lVar5;
  ulong uVar6;
  float fVar7;
  
  iVar4 = *(int *)(this + 0x3d0);
  *(int *)(this + 0x3dc) = iVar4;
  if (param_1 <= 0.0) {
    if (this[0x32aa] != (GJBaseGameLayer)0x0) goto LAB_0098cb5c;
    if (param_1 <= 0.0) goto LAB_0098cb18;
    if (param_2) goto LAB_0098cb0c;
    *(int *)(this + 0x3d8) = *(int *)(this + 0x3d8) + 2;
LAB_0098cba8:
    GVar2 = this[0x3779];
  }
  else {
    fVar7 = *(float *)(this + 0x330) * DAT_0098cc40;
    if (!param_2) {
      *(int *)(this + 0x3d0) = iVar4 + 2;
      *(int *)(this + 0x3e4) = *(int *)(this + 0x3e4) + (int)fVar7;
      if (this[0x32aa] != (GJBaseGameLayer)0x0) goto LAB_0098cb5c;
      *(int *)(this + 0x3d8) = *(int *)(this + 0x3d8) + 2;
      goto LAB_0098cba8;
    }
    *(int *)(this + 0x3d0) = iVar4 + 1;
    *(int *)(this + 0x3e4) = (int)((float)*(uint *)(this + 0x3e4) + (float)(int)fVar7 * 0.5);
    if (this[0x32aa] != (GJBaseGameLayer)0x0) goto LAB_0098cb5c;
LAB_0098cb0c:
    *(int *)(this + 0x3d8) = *(int *)(this + 0x3d8) + 1;
LAB_0098cb18:
    GVar2 = this[0x3779];
  }
  if ((GVar2 == (GJBaseGameLayer)0x0) && (this[0x377a] == (GJBaseGameLayer)0x0)) {
    param_3 = true;
  }
  processQueuedButtons(this,param_1,param_3);
  uVar1 = *(uint *)(this + 0x3438);
  lVar5 = *(long *)(this + 0x3368);
  uVar6 = lVar5 - *(long *)(this + 0x3360) >> 4;
  if ((ulong)(long)(int)uVar1 < uVar6) {
    lVar3 = *(long *)(this + 0x3360) + (long)(int)uVar1 * 0x10;
    iVar4 = *(int *)(this + 0x3344);
    *(int *)(this + 0x3344) = *(int *)(this + 0x3dc);
    iVar4 = *(int *)(this + 0x3dc) - iVar4;
    do {
      *(int *)(lVar3 + 8) = iVar4;
      lVar3 = lVar3 + 0x10;
      iVar4 = 0;
    } while (lVar3 != lVar5);
    *(uint *)(this + 0x3438) = uVar1 + 1 + (int)uVar6 + ~uVar1;
  }
  updateReplay();
LAB_0098cb5c:
  if (0 < *(int *)(this + 0x894)) {
    if (*(int *)(this + 0x898) + -1 < 0) {
      *(int *)(this + 0x894) = *(int *)(this + 0x894) + -1;
      *(undefined4 *)(this + 0x898) = 0x78;
      return;
    }
    *(int *)(this + 0x898) = *(int *)(this + 0x898) + -1;
  }
  return;
}


/* END FUNCTION 0098caa0 */

/* SOURCE: Dropbox extraction part-00085.c */
/* ===== 00994970 checkCollisions ===== */
/* ABI signature: undefined __thiscall checkCollisions(GJBaseGameLayer * this, PlayerObject * param_1, float param_2, bool param_3) */

/* GJBaseGameLayer::checkCollisions(PlayerObject*, float, bool) */

void __thiscall
GJBaseGameLayer::checkCollisions
          (GJBaseGameLayer *this,PlayerObject *param_1,float param_2,bool param_3)

{
  uint uVar1;
  GJBaseGameLayer GVar2;
  GJBaseGameLayer GVar3;
  bool bVar4;
  undefined *puVar5;
  PlayerObject PVar6;
  char cVar7;
  byte bVar8;
  int iVar9;
  long lVar10;
  undefined8 uVar11;
  float *pfVar12;
  long lVar13;
  long lVar14;
  CCRect *pCVar15;
  CCRect *pCVar16;
  OBB2D *this_00;
  OBB2D *this_01;
  ulong uVar17;
  ulong uVar18;
  ulong uVar19;
  long lVar20;
  int iVar21;
  long *plVar22;
  ulong uVar23;
  PlayerObject PVar24;
  ulong uVar25;
  GJBaseGameLayer GVar26;
  PlayerObject PVar27;
  long lVar28;
  GameObject *pGVar29;
  int iVar30;
  ulong uVar31;
  code *pcVar32;
  vector *pvVar33;
  code *pcVar34;
  ulong uVar35;
  float fVar36;
  float fVar37;
  double dVar38;
  float fVar39;
  double dVar40;
  float fVar41;
  float fVar42;
  int local_5c;
  int local_58;
  int local_54;
  uint local_20;
  CCPoint aCStack_10 [8];
  long local_8;
  
  local_8 = *(long *)PTR___stack_chk_guard_0132a970;
  GVar2 = *(GJBaseGameLayer *)(param_1 + 0x548);
  param_1[0x548] = (PlayerObject)0x0;
  PlayerObject::preCollision(param_1);
  fVar42 = 0.0;
  if (*(float *)(param_1 + 0x9c8) != 1.0) {
    fVar42 = *(float *)(param_1 + 0xa80) * (1.0 - *(float *)(param_1 + 0x9c8)) * 0.5;
  }
  GVar26 = (GJBaseGameLayer)0x0;
  fVar41 = *(float *)(param_1 + 0xa80) * 0.5;
  fVar39 = (fVar41 + DAT_009958e4) - fVar42;
  if (this[0x311] == (GJBaseGameLayer)0x0) {
    GVar26 = (GJBaseGameLayer)0x1;
    cVar7 = PlayerObject::isFlying(param_1);
    if (((cVar7 == '\0') && (param_1[0x993] == (PlayerObject)0x0)) &&
       (param_1[0x996] == (PlayerObject)0x0)) {
      GVar26 = this[0x412];
    }
  }
  PVar24 = param_1[0xc30];
  GVar3 = this[0x310e];
  param_1[0xc30] = (PlayerObject)0x0;
  if (GVar3 == (GJBaseGameLayer)0x0) {
    if (param_1[0x99a] == (PlayerObject)0x0) {
LAB_00994a40:
      PVar6 = (PlayerObject)0x0;
    }
    else {
      pfVar12 = (float *)(**(code **)(*(long *)param_1 + 0xc0))();
      PVar6 = (PlayerObject)(*pfVar12 < -30.0);
    }
  }
  else {
    pfVar12 = (float *)(**(code **)(*(long *)param_1 + 0xc0))();
    if (-30.0 <= *pfVar12) goto LAB_00994a40;
    PVar6 = (PlayerObject)0x0;
    pcVar34 = *(code **)(*(long *)param_1 + 0xc0);
    pcVar32 = *(code **)(*(long *)param_1 + 0xb8);
    *(undefined8 *)(param_1 + 0xac8) = 0;
    lVar10 = (*pcVar34)(param_1);
    cocos2d::CCPoint::CCPoint(aCStack_10,-30.0,*(float *)(lVar10 + 4));
    (*pcVar32)(param_1,aCStack_10);
  }
  lVar10 = (**(code **)(*(long *)param_1 + 0xc0))();
  if ((fVar39 <= *(float *)(lVar10 + 4)) ||
     ((GVar26 != (GJBaseGameLayer)0x0 &&
      (((cVar7 = PlayerObject::isFlying(param_1), cVar7 != '\0' ||
        (param_1[0x993] != (PlayerObject)0x0)) ||
       ((this[0x412] != (GJBaseGameLayer)0x0 || (param_1[0x996] != (PlayerObject)0x0)))))))) {
    lVar10 = (**(code **)(*(long *)param_1 + 0xc0))();
    if (fVar42 + *(float *)(this + 0x3690) < *(float *)(lVar10 + 4)) {
      PVar6 = (PlayerObject)0x1;
    }
joined_r0x00994b30:
    if ((byte)GVar2 < (byte)GVar26) goto LAB_00994b34;
LAB_00994a84:
    if ((bool)PVar6) {
LAB_00994a88:
      if (PVar24 != (PlayerObject)0x0) {
        if (!param_3) {
          (**(code **)(*(long *)this + 0x500))(this,param_1,0);
        }
LAB_00994a94:
        uVar11 = 1;
        goto LAB_00994a98;
      }
    }
  }
  else {
    if (param_1[0x997] == (PlayerObject)0x0) {
      if (param_1[0x9f4] == (PlayerObject)0x0) {
        pcVar34 = *(code **)(*(long *)param_1 + 0xb8);
        pfVar12 = (float *)(**(code **)(*(long *)param_1 + 0xc0))(param_1);
        cocos2d::CCPoint::CCPoint(aCStack_10,*pfVar12,fVar39);
        (*pcVar34)(param_1,aCStack_10);
        PlayerObject::hitGround(param_1,(GameObject *)0x0,false);
        PlayerObject::updateCollide(param_1,1,0);
        goto joined_r0x00994b30;
      }
    }
    else {
      PVar6 = (PlayerObject)0x1;
      cVar7 = PlayerObject::isSafeFlip(param_1,DAT_009958e8);
      if (cVar7 != '\0') {
        pcVar34 = *(code **)(*(long *)param_1 + 0xb8);
        pfVar12 = (float *)(**(code **)(*(long *)param_1 + 0xc0))(param_1);
        cocos2d::CCPoint::CCPoint(aCStack_10,*pfVar12,fVar39);
        (*pcVar34)(param_1,aCStack_10);
        PlayerObject::hitGround(param_1,(GameObject *)0x0,true);
        PlayerObject::updateCollide(param_1,0,0);
        param_1[0x9e4] = (PlayerObject)0x0;
        uVar11 = 0;
        goto LAB_00994a98;
      }
    }
    if ((byte)GVar26 <= (byte)GVar2) goto LAB_00994a84;
LAB_00994b34:
    PVar27 = (PlayerObject)0x0;
    fVar39 = (float)getMaxPortalY(this);
    fVar36 = (float)getMinPortalY(this);
    fVar37 = fVar39 - *(float *)(this + 0x784);
    if (param_1[0x991] != (PlayerObject)0x0) {
      PVar27 = param_1[0x95d];
    }
    fVar39 = (fVar39 - fVar41) + fVar42;
    lVar10 = (**(code **)(*(long *)param_1 + 0xc0))(param_1);
    if (fVar39 < *(float *)(lVar10 + 4)) {
      if ((param_1[0x989] == (PlayerObject)0x0) ||
         (lVar10 = (**(code **)(*(long *)param_1 + 0xc0))(),
         *(float *)(lVar10 + 4) <= fVar41 + fVar39)) {
        cVar7 = PlayerObject::destroyFromHitHead(param_1);
        if ((cVar7 == '\0') || (param_1[0x997] != (PlayerObject)0x0)) {
          bVar4 = false;
        }
        else {
          bVar4 = true;
          cVar7 = PlayerObject::isSafeHeadTest(param_1);
          if (cVar7 == '\0') {
            PVar6 = (PlayerObject)0x1;
            goto LAB_00994a88;
          }
        }
        dVar38 = (double)PlayerObject::getYVelocity(param_1);
        if (param_1[0x997] == (PlayerObject)0x0) {
          bVar8 = 0;
        }
        else {
          bVar8 = PlayerObject::canStickToGround(param_1);
          bVar8 = bVar8 & fVar37 != 0.0;
        }
        pcVar34 = *(code **)(*(long *)param_1 + 0xb8);
        pfVar12 = (float *)(**(code **)(*(long *)param_1 + 0xc0))(param_1);
        cocos2d::CCPoint::CCPoint(aCStack_10,*pfVar12,fVar39);
        (*pcVar34)(param_1,aCStack_10);
        if (bVar4) {
          PlayerObject::pushDown(param_1);
        }
        else {
          dVar40 = (double)PlayerObject::getYVelocity(param_1);
          if (0.0 < dVar40) {
            PlayerObject::hitGround(param_1,(GameObject *)0x0,(bool)((byte)param_1[0x997] ^ 1));
          }
        }
        fVar39 = (float)dVar38;
        PlayerObject::updateCollide(param_1,param_1[0x997],0);
        if (bVar8 == 0) {
LAB_00994c34:
          bVar8 = 0.0 < fVar37 & ((byte)param_1[0x997] ^ 1);
          goto joined_r0x00995670;
        }
        dVar40 = (double)fVar39;
        dVar38 = (double)PlayerObject::getYVelocity(param_1);
        if (dVar40 <= dVar38) goto LAB_00994c34;
        goto LAB_00994c58;
      }
LAB_009951b0:
      PVar6 = (PlayerObject)0x1;
      goto LAB_00994a88;
    }
    fVar42 = (fVar41 + fVar36) - fVar42;
    lVar10 = (**(code **)(*(long *)param_1 + 0xc0))();
    if (fVar42 <= *(float *)(lVar10 + 4)) goto LAB_00994a84;
    if ((param_1[0x989] != (PlayerObject)0x0) &&
       (lVar10 = (**(code **)(*(long *)param_1 + 0xc0))(), *(float *)(lVar10 + 4) < fVar42 - fVar41)
       ) {
      PVar6 = (PlayerObject)0x1;
      goto LAB_00994a88;
    }
    cVar7 = PlayerObject::destroyFromHitHead(param_1);
    if ((cVar7 == '\0') || (param_1[0x997] == (PlayerObject)0x0)) {
      bVar8 = 0;
      dVar38 = (double)PlayerObject::getYVelocity(param_1);
      fVar39 = (float)dVar38;
      if (param_1[0x997] == (PlayerObject)0x0) {
        bVar8 = PlayerObject::canStickToGround(param_1);
        bVar8 = bVar8 & fVar37 != 0.0;
      }
      cVar7 = PlayerObject::canStickToGround(param_1);
      if ((cVar7 == '\0') && (*(float *)(this + 0x1a8) != *(float *)(this + 0x1ac))) {
        pcVar34 = *(code **)(*(long *)param_1 + 0xb8);
        pfVar12 = (float *)(**(code **)(*(long *)param_1 + 0xc0))(param_1);
        fVar41 = *pfVar12;
        fVar36 = 1.0;
      }
      else {
        pcVar34 = *(code **)(*(long *)param_1 + 0xb8);
        pfVar12 = (float *)(**(code **)(*(long *)param_1 + 0xc0))(param_1);
        fVar41 = *pfVar12;
        fVar36 = 0.0;
      }
      cocos2d::CCPoint::CCPoint(aCStack_10,fVar41,fVar42 + fVar36);
      (*pcVar34)(param_1,aCStack_10);
      if (((param_1[0x991] == (PlayerObject)0x0) && (param_1[0x99c] == (PlayerObject)0x0)) ||
         (dVar38 = (double)PlayerObject::getYVelocity(param_1), dVar38 < 0.0)) {
        PlayerObject::hitGround(param_1,(GameObject *)0x0,(bool)param_1[0x997]);
      }
    }
    else {
      cVar7 = PlayerObject::isSafeHeadTest(param_1);
      if (cVar7 == '\0') goto LAB_009951b0;
      dVar38 = (double)PlayerObject::getYVelocity(param_1);
      fVar39 = (float)dVar38;
      if (param_1[0x997] == (PlayerObject)0x0) {
        bVar8 = PlayerObject::canStickToGround(param_1);
        pcVar34 = *(code **)(*(long *)param_1 + 0xc0);
        pcVar32 = *(code **)(*(long *)param_1 + 0xb8);
        bVar8 = bVar8 & fVar37 != 0.0;
      }
      else {
        bVar8 = 0;
        pcVar34 = *(code **)(*(long *)param_1 + 0xc0);
        pcVar32 = *(code **)(*(long *)param_1 + 0xb8);
      }
      pfVar12 = (float *)(*pcVar34)(param_1);
      cocos2d::CCPoint::CCPoint(aCStack_10,*pfVar12,fVar42 + 0.0);
      (*pcVar32)(param_1,aCStack_10);
      PlayerObject::pushDown(param_1);
    }
    PlayerObject::updateCollide(param_1,(byte)param_1[0x997] ^ 1,0);
    if (bVar8 != 0) {
      dVar40 = (double)fVar39;
      dVar38 = (double)PlayerObject::getYVelocity(param_1);
      if (dVar40 < dVar38) goto LAB_00994c58;
    }
    bVar8 = fVar37 < 0.0 & (byte)param_1[0x997];
joined_r0x00995670:
    if ((bVar8 != 0) && (PVar27 != (PlayerObject)0x0)) {
      dVar40 = (double)fVar39;
LAB_00994c58:
      PlayerObject::setYVelocity(dVar40,(int)param_1);
    }
    param_1[0x989] = (PlayerObject)0x0;
    if ((bool)PVar6) goto LAB_00994a88;
  }
  param_1[0xc30] = PVar6;
  pfVar12 = (float *)(**(code **)(*(long *)param_1 + 0xc0))(param_1);
  if (*pfVar12 <= 0.0) {
    uVar31 = 1;
    lVar10 = (**(code **)(*(long *)param_1 + 0xc0))();
    if (0.0 < *(float *)(lVar10 + 4)) {
      iVar21 = 0;
      local_58 = 1;
      fVar42 = DAT_009958ec;
      goto LAB_00994d2c;
    }
    local_58 = 1;
    local_5c = 1;
    local_54 = 0;
    local_20 = 0;
  }
  else {
    pfVar12 = (float *)(**(code **)(*(long *)param_1 + 0xc0))(param_1);
    fVar42 = DAT_009958ec;
    if (*pfVar12 < DAT_009958ec) {
      pfVar12 = (float *)(**(code **)(*(long *)param_1 + 0xc0))();
      fVar39 = *pfVar12 * *(float *)(this + 0x3688);
    }
    else {
      fVar39 = *(float *)(this + 0x3688) * DAT_009958ec;
    }
    iVar21 = (int)fVar39;
    local_58 = iVar21 + 1;
    uVar31 = (ulong)local_58;
    lVar10 = (**(code **)(*(long *)param_1 + 0xc0))();
    if (*(float *)(lVar10 + 4) <= 0.0) {
      local_5c = 1;
      local_54 = 0;
      uVar31 = (ulong)local_58;
    }
    else {
LAB_00994d2c:
      lVar10 = (**(code **)(*(long *)param_1 + 0xc0))();
      if (*(float *)(lVar10 + 4) < fVar42) {
        lVar10 = (**(code **)(*(long *)param_1 + 0xc0))();
        local_54 = (int)(*(float *)(lVar10 + 4) * *(float *)(this + 0x368c));
        local_5c = local_54 + 1;
      }
      else {
        local_54 = (int)(*(float *)(this + 0x368c) * fVar42);
        local_5c = local_54 + 1;
      }
    }
    if (iVar21 < 2) {
      local_20 = 0;
    }
    else {
      local_20 = iVar21 - 1;
    }
  }
  lVar10 = *(long *)(this + 0x3598);
  lVar28 = *(long *)(this + 0x35a0) - lVar10 >> 3;
  iVar21 = (int)lVar28 + -1;
  if (uVar31 <= lVar28 - 1U) {
    iVar21 = local_58;
  }
  if (local_54 < 2) {
    local_54 = 0;
  }
  else {
    local_54 = local_54 + -1;
  }
  *(undefined4 *)(this + 0x31f4) = 0;
  *(undefined4 *)(this + 0x3218) = 0;
  if ((lVar10 != *(long *)(this + 0x35a0)) && ((int)local_20 <= iVar21)) {
    uVar17 = (ulong)local_54;
    uVar31 = -(ulong)(local_20 >> 0x1f) & 0xfffffff800000000 | (ulong)local_20 << 3;
    while( true ) {
      plVar22 = *(long **)(lVar10 + uVar31);
      if (plVar22 != (long *)0x0) {
        lVar10 = plVar22[1] - *plVar22 >> 3;
        iVar9 = (int)lVar10 + -1;
        if ((ulong)(long)local_5c <= lVar10 - 1U) {
          iVar9 = local_5c;
        }
        if (local_54 <= iVar9) {
          uVar25 = uVar17;
          lVar10 = uVar17 << 3;
          lVar28 = uVar17 << 2;
          iVar30 = local_54;
          while( true ) {
            puVar5 = PTR_mIDCompSort_0132e6f0;
            pvVar33 = *(vector **)(*plVar22 + lVar10);
            if (pvVar33 != (vector *)0x0) {
              uVar35 = uVar25 >> 6;
              uVar18 = 1L << ((uint)uVar25 & 0x3f);
              lVar13 = **(long **)(*(long *)(this + 0x3670) + uVar31);
              uVar19 = *(ulong *)(lVar13 + uVar35 * 8);
              uVar1 = *(uint *)(**(long **)(*(long *)(this + 0x3640) + uVar31) + lVar28);
              if ((uVar19 & uVar18) != 0) {
                lVar20 = *(long *)pvVar33;
                uVar23 = -(ulong)(uVar1 >> 0x1f) & 0xfffffff800000000 | (ulong)uVar1 << 3;
                lVar14 = lVar20 + uVar23;
                if (lVar20 != lVar14) {
                  std::
                  __introsort_loop<__gnu_cxx::__normal_iterator<GameObject**,std::vector<GameObject*,std::allocator<GameObject*>>>,long,__gnu_cxx::__ops::_Iter_comp_iter<bool(*)(GameObject*const&,GameObject*const&)>>
                            (lVar20,lVar14,(0x3f - LZCOUNT((long)uVar23 >> 3)) * 2,
                             PTR_mIDCompSort_0132e6f0);
                  if ((long)uVar23 < 0x88) {
                    std::
                    __insertion_sort<__gnu_cxx::__normal_iterator<GameObject**,std::vector<GameObject*,std::allocator<GameObject*>>>,__gnu_cxx::__ops::_Iter_comp_iter<bool(*)(GameObject*const&,GameObject*const&)>>
                              (lVar20,lVar14,puVar5);
                  }
                  else {
                    lVar13 = lVar20 + 0x80;
                    std::
                    __insertion_sort<__gnu_cxx::__normal_iterator<GameObject**,std::vector<GameObject*,std::allocator<GameObject*>>>,__gnu_cxx::__ops::_Iter_comp_iter<bool(*)(GameObject*const&,GameObject*const&)>>
                              (lVar20,lVar13,puVar5);
                    if (lVar14 != lVar13) {
                      do {
                        lVar20 = lVar13 + 8;
                        std::
                        __unguarded_linear_insert<__gnu_cxx::__normal_iterator<GameObject**,std::vector<GameObject*,std::allocator<GameObject*>>>,__gnu_cxx::__ops::_Val_comp_iter<bool(*)(GameObject*const&,GameObject*const&)>>
                                  (lVar13,PTR_mIDCompSort_0132e6f0);
                        lVar13 = lVar20;
                      } while (lVar14 != lVar20);
                    }
                  }
                  lVar13 = **(long **)(*(long *)(this + 0x3670) + uVar31);
                  uVar19 = *(ulong *)(lVar13 + uVar35 * 8);
                }
                if (0 < (int)uVar1) {
                  lVar20 = *(long *)pvVar33;
                  lVar14 = 0;
                  do {
                    *(int *)(*(long *)(lVar20 + lVar14 * 8) + 0x270) = (int)lVar14;
                    lVar14 = lVar14 + 1;
                  } while ((int)lVar14 < (int)uVar1);
                }
                *(ulong *)(lVar13 + uVar35 * 8) = uVar19 & (uVar18 ^ 0xffffffffffffffff);
              }
              collisionCheckObjects(this,param_1,pvVar33,uVar1,param_2);
            }
            iVar30 = iVar30 + 1;
            lVar10 = lVar10 + 8;
            lVar28 = lVar28 + 4;
            uVar25 = uVar25 + 1;
            if (iVar9 < iVar30) break;
            plVar22 = *(long **)(*(long *)(this + 0x3598) + uVar31);
          }
        }
      }
      uVar31 = uVar31 + 8;
      local_20 = local_20 + 1;
      if (iVar21 < (int)local_20) break;
      lVar10 = *(long *)(this + 0x3598);
    }
  }
  if (0 < *(int *)(this + 0x35e0)) {
    collisionCheckObjects(this,param_1,(vector *)(this + 0x35c8),*(int *)(this + 0x35e0),param_2);
  }
  if (*(long *)(param_1 + 0x5f0) == 0) {
    PVar24 = (PlayerObject)0x0;
  }
  else {
    PVar24 = param_1[0x648];
  }
  iVar21 = 0;
  pCVar15 = (CCRect *)(**(code **)(*(long *)param_1 + 0x520))();
  fVar42 = (float)cocos2d::CCRect::getMaxX(pCVar15);
  fVar39 = (float)cocos2d::CCRect::getMinX(pCVar15);
  fVar41 = (float)cocos2d::CCRect::getMaxY(pCVar15);
  fVar36 = (float)cocos2d::CCRect::getMinY(pCVar15);
  iVar9 = *(int *)(this + 0x31f4);
  if (0 < iVar9) {
    do {
      while( true ) {
        pGVar29 = *(GameObject **)(*(long *)(this + 0x3200) + (long)((iVar9 + -1) - iVar21) * 8);
        cVar7 = GameObject::getGroupDisabled(pGVar29);
        if (cVar7 == '\0') break;
LAB_00995280:
        iVar9 = *(int *)(this + 0x31f4);
        iVar21 = iVar21 + 1;
        if (iVar9 <= iVar21) goto LAB_00995390;
      }
      pCVar16 = (CCRect *)GameObject::getObjectRectPointer(pGVar29);
      if ((PVar24 != (PlayerObject)0x0) && (0 < *(short *)(pGVar29 + 0x480))) {
        bVar8 = PlayerObject::testForMoving(param_1,param_2,pGVar29);
        PVar24 = (PlayerObject)(bVar8 ^ 1);
      }
      fVar37 = (float)cocos2d::CCRect::getMinX(pCVar16);
      if ((((fVar42 < fVar37) ||
           (fVar37 = (float)cocos2d::CCRect::getMaxX(pCVar16), fVar37 < fVar39)) ||
          (fVar37 = (float)cocos2d::CCRect::getMinY(pCVar16), fVar41 < fVar37)) ||
         (fVar37 = (float)cocos2d::CCRect::getMaxY(pCVar16), fVar37 < fVar36)) goto LAB_00995280;
      iVar21 = iVar21 + 1;
      PlayerObject::collidedWithObject(param_1,param_2,pGVar29);
      pCVar16 = (CCRect *)(**(code **)(*(long *)param_1 + 0x520))(param_1);
      cocos2d::CCRect::operator=(pCVar15,pCVar16);
      fVar42 = (float)cocos2d::CCRect::getMaxX(pCVar15);
      fVar39 = (float)cocos2d::CCRect::getMinX(pCVar15);
      fVar41 = (float)cocos2d::CCRect::getMaxY(pCVar15);
      fVar36 = (float)cocos2d::CCRect::getMinY(pCVar15);
      iVar9 = *(int *)(this + 0x31f4);
    } while (iVar21 < iVar9);
  }
LAB_00995390:
  if ((*(PlayerObject **)(this + 0xdf8))[0x998] != (PlayerObject)0x0) {
    PlayerObject::removePlacedCheckpoint(*(PlayerObject **)(this + 0xdf8));
  }
  lVar10 = 0;
  iVar21 = 0;
  pCVar16 = (CCRect *)(**(code **)(*(long *)param_1 + 0x520))(param_1);
  cocos2d::CCRect::operator=(pCVar15,pCVar16);
  fVar42 = (float)cocos2d::CCRect::getMaxX(pCVar15);
  fVar39 = (float)cocos2d::CCRect::getMinX(pCVar15);
  fVar41 = (float)cocos2d::CCRect::getMaxY(pCVar15);
  fVar36 = (float)cocos2d::CCRect::getMinY(pCVar15);
  (**(code **)(*(long *)param_1 + 0x610))(param_1);
  if (0 < *(int *)(this + 0x3218)) {
    do {
      pGVar29 = *(GameObject **)(*(long *)(this + 0x3220) + lVar10);
      cVar7 = GameObject::getGroupDisabled(pGVar29);
      if (cVar7 == '\0') {
        pCVar15 = (CCRect *)GameObject::getObjectRectPointer(pGVar29);
        if (*(float *)(pGVar29 + 0x374) <= 0.0) {
          fVar37 = (float)cocos2d::CCRect::getMinX(pCVar15);
          if (((fVar37 <= fVar42) &&
              (fVar37 = (float)cocos2d::CCRect::getMaxX(pCVar15), fVar39 <= fVar37)) &&
             ((fVar37 = (float)cocos2d::CCRect::getMinY(pCVar15), fVar37 <= fVar41 &&
              (fVar37 = (float)cocos2d::CCRect::getMaxY(pCVar15), fVar36 <= fVar37))))
          goto LAB_00995474;
        }
        else {
          cVar7 = playerCircleCollision(this,param_1,pGVar29);
          if (cVar7 != '\0') {
LAB_00995474:
            if ((pGVar29[0x2e8] != (GameObject)0x0) &&
               ((*(char *)(*(long *)(this + 0xe08) + 0x1b7) == '\0' ||
                (*(float *)(pGVar29 + 0x374) <= 0.0)))) {
              this_00 = (OBB2D *)(**(code **)(*(long *)pGVar29 + 0x608))(pGVar29);
              this_01 = (OBB2D *)(**(code **)(*(long *)param_1 + 0x608))(param_1);
              cVar7 = OBB2D::overlaps1Way(this_00,this_01);
              if ((cVar7 == '\0') || (cVar7 = OBB2D::overlaps1Way(this_01,this_00), cVar7 == '\0'))
              goto LAB_00995418;
            }
            if (param_3) goto LAB_00994a94;
            (**(code **)(*(long *)this + 0x500))(this,param_1,pGVar29);
            uVar11 = 1;
            goto LAB_00994a98;
          }
        }
      }
LAB_00995418:
      iVar21 = iVar21 + 1;
      lVar10 = lVar10 + 8;
    } while (iVar21 < *(int *)(this + 0x3218));
  }
  PlayerObject::postCollision(param_1,param_2,(bool)this[0x3778]);
  uVar11 = 0;
LAB_00994a98:
  if (local_8 != *(long *)PTR___stack_chk_guard_0132a970) {
                    /* WARNING: Subroutine does not return */
    __stack_chk_fail(uVar11);
  }
  return;
}


/* END FUNCTION 00994970 */

/* SOURCE: Dropbox extraction part-00085.c */
/* ===== 0099d2e8 loadUpToPosition ===== */
/* ABI signature: undefined __thiscall loadUpToPosition(GJBaseGameLayer * this, float param_1, int param_2, int param_3) */

/* GJBaseGameLayer::loadUpToPosition(float, int, int) */

void __thiscall
GJBaseGameLayer::loadUpToPosition(GJBaseGameLayer *this,float param_1,int param_2,int param_3)

{
  GJBaseGameLayer *pGVar1;
  void *pvVar2;
  double dVar3;
  float fVar4;
  bool bVar5;
  CCPoint *pCVar6;
  float *pfVar7;
  long lVar8;
  void *pvVar9;
  long *plVar10;
  long lVar11;
  code *pcVar12;
  int iVar13;
  int iVar14;
  float fVar15;
  float fVar16;
  float fVar17;
  double dVar18;
  float fVar19;
  float fVar20;
  float fVar21;
  CCPoint aCStack_18 [8];
  float local_10;
  float local_c;
  long local_8;
  
  local_8 = *(long *)PTR___stack_chk_guard_0132a970;
  (**(code **)(*(long *)this + 0x560))();
  resetSongTriggerValues(this);
  pcVar12 = *(code **)(*(long *)this + 0x550);
  cocos2d::CCPoint::CCPoint((CCPoint *)&local_10,param_1,0.0);
  fVar15 = (float)(*pcVar12)(this,(CCPoint *)&local_10,param_2,param_3,0,0);
  if (DAT_0099d6ac < fVar15) {
    fVar21 = DAT_0099d6a8;
    fVar15 = DAT_0099d6ac;
  }
  else {
    fVar21 = fVar15 / DAT_0099d6b8;
  }
  iVar14 = (int)((float)(int)fVar21 + 1.0);
  pCVar6 = (CCPoint *)(**(code **)(**(long **)(this + 0xdf8) + 0xc0))(*(long **)(this + 0xdf8));
  cocos2d::CCPoint::CCPoint(aCStack_18,pCVar6);
  (**(code **)(**(long **)(this + 0xdf8) + 0xb8))(*(long **)(this + 0xdf8),&DAT_01342da8);
  fVar21 = DAT_0099d6b8;
  dVar3 = DAT_0099d6b0;
  if (0 < iVar14) {
    fVar20 = 0.0;
    pGVar1 = this + 0x10f8;
    iVar13 = 0;
    do {
      fVar16 = fVar20 + fVar21;
      if (fVar16 <= fVar15) {
        dVar18 = dVar3;
        fVar20 = fVar16;
        fVar16 = fVar21;
      }
      else {
        fVar16 = fVar15 - fVar20;
        dVar18 = (double)fVar16;
        fVar20 = fVar16 + fVar20;
      }
      pcVar12 = *(code **)(*(long *)this + 0x558);
      *(double *)(this + 0x3c0) = *(double *)(this + 0x3c0) + dVar18;
      *(double *)(this + 0x3b8) = *(double *)(this + 0x3b8) + dVar18;
      (*pcVar12)((CCPoint *)&local_10,fVar20,this);
      fVar4 = local_10;
      pfVar7 = (float *)(**(code **)(**(long **)(this + 0xdf8) + 0xc0))(*(long **)(this + 0xdf8));
      fVar19 = local_c;
      fVar17 = *pfVar7;
      lVar8 = (**(code **)(**(long **)(this + 0xdf8) + 0xc0))(*(long **)(this + 0xdf8));
      fVar19 = fVar19 - *(float *)(lVar8 + 4);
      (**(code **)(**(long **)(this + 0xdf8) + 0xb8))(*(long **)(this + 0xdf8),(CCPoint *)&local_10)
      ;
      GJEffectManager::updateEffects(*(GJEffectManager **)(this + 0x9a8),fVar16);
      GJEffectManager::preCollisionCheck(*(GJEffectManager **)(this + 0x9a8));
      pvVar2 = *(void **)(this + 0x1100);
      while (pvVar2 != (void *)0x0) {
        std::
        _Rb_tree<std::tuple<int,int,int>,std::tuple<int,int,int>,std::_Identity<std::tuple<int,int,int>>,std::less<std::tuple<int,int,int>>,std::allocator<std::tuple<int,int,int>>>
        ::_M_erase((_Rb_tree<std::tuple<int,int,int>,std::tuple<int,int,int>,std::_Identity<std::tuple<int,int,int>>,std::less<std::tuple<int,int,int>>,std::allocator<std::tuple<int,int,int>>>
                    *)(this + 0x10f0),*(_Rb_tree_node **)((long)pvVar2 + 0x18));
        pvVar9 = *(void **)((long)pvVar2 + 0x10);
        operator_delete(pvVar2);
        pvVar2 = pvVar9;
      }
      *(GJBaseGameLayer **)(this + 0x1108) = pGVar1;
      *(undefined8 *)(this + 0x1100) = 0;
      *(GJBaseGameLayer **)(this + 0x1110) = pGVar1;
      *(undefined8 *)(this + 0x1118) = 0;
      GJEffectManager::updateSpawnTriggers(*(GJEffectManager **)(this + 0x9a8),fVar16);
      pvVar2 = *(void **)(this + 0x1100);
      while (pvVar2 != (void *)0x0) {
        std::
        _Rb_tree<std::tuple<int,int,int>,std::tuple<int,int,int>,std::_Identity<std::tuple<int,int,int>>,std::less<std::tuple<int,int,int>>,std::allocator<std::tuple<int,int,int>>>
        ::_M_erase((_Rb_tree<std::tuple<int,int,int>,std::tuple<int,int,int>,std::_Identity<std::tuple<int,int,int>>,std::less<std::tuple<int,int,int>>,std::allocator<std::tuple<int,int,int>>>
                    *)(this + 0x10f0),*(_Rb_tree_node **)((long)pvVar2 + 0x18));
        pvVar9 = *(void **)((long)pvVar2 + 0x10);
        operator_delete(pvVar2);
        pvVar2 = pvVar9;
      }
      lVar8 = *(long *)(this + 0x9a8);
      *(GJBaseGameLayer **)(this + 0x1108) = pGVar1;
      *(undefined8 *)(this + 0x1100) = 0;
      *(GJBaseGameLayer **)(this + 0x1110) = pGVar1;
      *(undefined8 *)(this + 0x1118) = 0;
      *(float *)(lVar8 + 0x7c0) = fVar4 - fVar17;
      *(float *)(lVar8 + 0x7c4) = fVar19;
      *(float *)(lVar8 + 0x7c8) = fVar4 - fVar17;
      *(float *)(lVar8 + 0x7cc) = fVar19;
      GJEffectManager::updateTimers(fVar16,1.0);
      GJEffectManager::prepareMoveActions(*(GJEffectManager **)(this + 0x9a8),fVar16,false);
      bVar5 = iVar14 + -1 == iVar13;
      iVar13 = iVar13 + 1;
      processMoveActionsStep(this,fVar16,bVar5);
      GJEffectManager::postMoveActions(*(GJEffectManager **)(this + 0x9a8));
      updateCollisionBlocks(this);
      checkSpawnObjects(this);
      *(undefined4 *)(this + 0x33c) = *(undefined4 *)(this + 0x340);
      checkSpawnObjects(this);
      GJEffectManager::postCollisionCheck(*(GJEffectManager **)(this + 0x9a8));
      GJEffectManager::processColors(*(GJEffectManager **)(this + 0x9a8));
    } while (iVar13 != iVar14);
  }
  lVar8 = *(long *)(this + 0xdf8);
  *(undefined8 *)(lVar8 + 0x9a8) = 0;
  *(undefined8 *)(lVar8 + 0x9b0) = 0;
  PlayerObject::setYVelocity(0.0,(int)lVar8);
  toggleLockPlayer(this,false,true);
  toggleLockPlayer(this,false,false);
  plVar10 = *(long **)(this + 0xdf8);
  lVar8 = *(long *)(this + 0x9a8);
  lVar11 = *plVar10;
  *(undefined4 *)(lVar8 + 0x7c0) = 0;
  pcVar12 = *(code **)(lVar11 + 0xb8);
  *(undefined4 *)(lVar8 + 0x7c4) = 0;
  *(undefined4 *)(lVar8 + 0x7c8) = 0;
  *(undefined4 *)(lVar8 + 0x7cc) = 0;
  (*pcVar12)(plVar10,aCStack_18);
  if (local_8 != *(long *)PTR___stack_chk_guard_0132a970) {
                    /* WARNING: Subroutine does not return */
    __stack_chk_fail();
  }
  return;
}


/* END FUNCTION 0099d2e8 */

/* SOURCE: Dropbox extraction part-00085.c */
/* ===== 0099d808 update ===== */
/* ABI signature: undefined __thiscall update(GJBaseGameLayer * this, float param_1) */

/* GJBaseGameLayer::update(float) */

void __thiscall GJBaseGameLayer::update(GJBaseGameLayer *this,float param_1)

{
  GJBaseGameLayer GVar1;
  GJBaseGameLayer GVar2;
  GJBaseGameLayer GVar3;
  ulong uVar4;
  float fVar5;
  float fVar6;
  float fVar7;
  float fVar8;
  float fVar9;
  undefined8 *puVar10;
  bool bVar11;
  float fVar12;
  float fVar13;
  bool bVar14;
  char cVar15;
  int iVar16;
  long lVar17;
  float *pfVar18;
  CCPoint *pCVar19;
  FMODAudioEngine *this_00;
  void *pvVar20;
  PlayerObject *pPVar21;
  undefined8 uVar22;
  code *pcVar23;
  GJBaseGameLayer *pGVar24;
  long lVar25;
  ulong uVar26;
  long lVar27;
  long *plVar28;
  GJBaseGameLayer *pGVar29;
  byte bVar30;
  void *pvVar31;
  GJBaseGameLayer GVar32;
  long *plVar33;
  GJBaseGameLayer *pGVar34;
  long lVar35;
  undefined4 uVar36;
  undefined8 uVar37;
  double dVar38;
  double dVar39;
  double dVar40;
  double dVar41;
  float fVar42;
  double dVar43;
  float fVar44;
  float fVar45;
  double dVar46;
  double dVar47;
  double dVar48;
  float fVar49;
  int local_60;
  float local_5c;
  double local_58;
  int local_38;
  CCPoint aCStack_28 [8];
  CCPoint aCStack_20 [8];
  CCPoint aCStack_18 [8];
  float local_10 [2];
  long local_8;
  
  local_8 = *(long *)PTR___stack_chk_guard_0132a970;
  uVar37 = cocos2d::JniHelper::getPlatformTimestamp();
  tryResumeAudio(this);
  if ((this[0x32b8] == (GJBaseGameLayer)0x0) ||
     ((**(code **)(*(long *)this + 0x590))(*(undefined4 *)(this + 0x330),this),
     this[0x32b8] == (GJBaseGameLayer)0x0)) {
    local_58 = (double)param_1;
    *(undefined8 *)(this + 0x32b0) = 0;
    dVar43 = local_58 / (double)*(float *)(this + 0x330);
  }
  else {
    local_58 = (double)getModifiedDelta(this,param_1);
    dVar39 = DAT_0099e930;
    GVar1 = this[0x32b8];
    dVar43 = local_58 / (double)*(float *)(this + 0x330);
    if ((GVar1 != (GJBaseGameLayer)0x0) && (*(int *)(this + 0x3304) < 1)) {
      if (local_58 <= 0.0) goto LAB_0099d90c;
      plVar28 = *(long **)(this + 0xdf8);
      lVar17 = *(long *)(this + 0xe00);
      *(undefined1 *)((long)plVar28 + 0x95c) = 0;
      *(undefined1 *)(lVar17 + 0x95c) = 0;
      dVar47 = local_58 * dVar39;
      if (*(char *)((long)plVar28 + 0xa02) == '\0') {
        pcVar23 = *(code **)(*plVar28 + 0xb8);
        cocos2d::CCPoint::CCPoint((CCPoint *)local_10,(CCPoint *)(plVar28 + 0x14c));
        (*pcVar23)(plVar28,(CCPoint *)local_10);
      }
      if ((this[0x412] != (GJBaseGameLayer)0x0) &&
         (plVar28 = *(long **)(this + 0xe00), *(char *)((long)plVar28 + 0xa02) == '\0')) {
        pcVar23 = *(code **)(*plVar28 + 0xb8);
        cocos2d::CCPoint::CCPoint((CCPoint *)local_10,(CCPoint *)(plVar28 + 0x14c));
        (*pcVar23)(plVar28,(CCPoint *)local_10);
      }
      local_5c = *(float *)(this + 0x330);
      if (local_5c <= 1.0) {
        dVar38 = (double)local_5c;
      }
      else {
        dVar38 = 1.0;
      }
      fVar44 = (float)(int)((dVar47 / dVar38) * 4.0);
      if (fVar44 <= 1.0) {
        local_60 = 1;
        dVar38 = 1.0;
      }
      else {
        local_60 = (int)fVar44;
        dVar38 = (double)local_60;
      }
      this[0x30f8] = (GJBaseGameLayer)0x0;
      dVar41 = local_58 / dVar38;
      dVar47 = dVar47 / dVar38;
      dVar43 = dVar43 / dVar38;
      dVar39 = dVar41 * dVar39;
      if ((this[0x3292] == (GJBaseGameLayer)0x0) && (this[0x32b9] != (GJBaseGameLayer)0x0)) {
        cocos2d::CCDirector::sharedDirector();
        cocos2d::CCDirector::getWinSize();
        local_5c = *(float *)(this + 0x330);
        *(float *)(this + 0x4bc) = 15.0 - (DAT_0099e938 - local_10[0] * 0.5);
      }
      fVar12 = DAT_0099e93c;
      this[0x32b9] = (GJBaseGameLayer)0x0;
      fVar13 = DAT_0099e940;
      fVar44 = DAT_0099e940 * (float)*(int *)(this + 0x372c);
      fVar45 = DAT_0099e940 * (float)*(int *)(this + 0x3730);
      fVar49 = DAT_0099e940 * (float)*(int *)(this + 0x3734);
      fVar42 = DAT_0099e940 * (float)*(int *)(this + 0x3718);
      fVar5 = DAT_0099e940 * (float)*(int *)(this + 0x371c);
      fVar6 = DAT_0099e940 * (float)*(int *)(this + 0x3720);
      fVar7 = DAT_0099e940 * (float)*(int *)(this + 0x3724);
      fVar8 = DAT_0099e940 * (float)*(int *)(this + 0x3728);
      fVar9 = DAT_0099e940 * (float)*(int *)(this + 0x3738);
      *(int *)(this + 0x3714) =
           (int)((float)*(int *)(this + 0x36e4) * fVar12 +
                DAT_0099e940 * (float)*(int *)(this + 0x3714));
      *(int *)(this + 0x3730) = (int)((float)*(int *)(this + 0x3700) * fVar12 + fVar45);
      *(int *)(this + 0x3734) = (int)((float)*(int *)(this + 0x3704) * fVar12 + fVar49);
      *(int *)(this + 0x372c) = (int)((float)*(int *)(this + 0x36fc) * fVar12 + fVar44);
      *(int *)(this + 0x3718) = (int)((float)*(int *)(this + 0x36e8) * fVar12 + fVar42);
      *(int *)(this + 0x371c) = (int)((float)*(int *)(this + 0x36ec) * fVar12 + fVar5);
      *(int *)(this + 0x3720) = (int)((float)*(int *)(this + 0x36f0) * fVar12 + fVar6);
      *(int *)(this + 0x3724) = (int)((float)*(int *)(this + 0x36f4) * fVar12 + fVar7);
      *(int *)(this + 0x3728) = (int)((float)*(int *)(this + 0x36f8) * fVar12 + fVar8);
      *(int *)(this + 0x3738) = (int)((float)*(int *)(this + 0x3708) * fVar12 + fVar9);
      *(int *)(this + 0x373c) =
           (int)((float)*(int *)(this + 0x370c) * fVar12 + fVar13 * (float)*(int *)(this + 0x373c));
      *(int *)(this + 0x3740) =
           (int)((float)*(int *)(this + 0x3710) * fVar12 + fVar13 * (float)*(int *)(this + 0x3740));
      if (0 < local_60) {
        local_38 = 0;
        bVar11 = false;
LAB_0099dc64:
        puVar10 = *(void **)(this + 0x980);
        while (puVar10 != (void *)0x0) {
          pvVar31 = (void *)*puVar10;
          operator_delete(puVar10);
          puVar10 = pvVar31;
        }
        memset(*(void **)(this + 0x970),0,*(long *)(this + 0x978) << 3);
        *(undefined8 *)(this + 0x988) = 0;
        *(undefined8 *)(this + 0x980) = 0;
        this[0x3778] = (GJBaseGameLayer)0x0;
        cVar15 = shouldUseSubstepForButton(this,(float)dVar43);
        if (cVar15 == '\0') {
          bVar30 = (byte)this[0x3778] ^ 1;
          dVar38 = dVar41;
          dVar40 = dVar39;
          dVar46 = dVar43;
          dVar48 = dVar47;
        }
        else {
          this[0x3778] = (GJBaseGameLayer)0x1;
          bVar30 = 0;
          dVar38 = dVar41 * 0.5;
          dVar40 = dVar39 * 0.5;
          dVar46 = dVar43 * 0.5;
          dVar48 = dVar47 * 0.5;
        }
        fVar44 = (float)dVar38;
        fVar45 = (float)dVar40;
        do {
          *(undefined4 *)(this + 0x3454) = 0;
          bVar14 = false;
          GVar32 = GVar1;
          if (bVar30 == 1) {
            if (local_60 + -1 == local_38) {
              GVar32 = (GJBaseGameLayer)0x0;
            }
            bVar14 = local_60 + -1 == local_38;
          }
          *(undefined4 *)(this + 0x36e4) = 0;
          dVar40 = dVar38 + *(double *)(this + 0x3b8);
          *(undefined4 *)(this + 0x36e8) = 0;
          *(undefined4 *)(this + 0x36ec) = 0;
          *(undefined4 *)(this + 0x36f0) = 0;
          *(undefined4 *)(this + 0x36f4) = 0;
          *(undefined4 *)(this + 0x36f8) = 0;
          *(undefined4 *)(this + 0x36fc) = 0;
          *(undefined4 *)(this + 0x3700) = 0;
          *(undefined4 *)(this + 0x3704) = 0;
          *(undefined4 *)(this + 0x3708) = 0;
          *(undefined4 *)(this + 0x370c) = 0;
          *(undefined4 *)(this + 0x3710) = 0;
          *(double *)(this + 0x3b8) = dVar40;
          *(double *)(this + 0x3c8) = *(double *)(this + 0x3c8) + dVar46;
          if ((this[0x3570] == (GJBaseGameLayer)0x0) && (this[0x32aa] == (GJBaseGameLayer)0x0)) {
            *(double *)(this + 0x3560) = *(double *)(this + 0x3560) + dVar46;
            if (this[0x3778] == (GJBaseGameLayer)0x0) {
              iVar16 = *(int *)(this + 0x3568) + 2;
            }
            else {
              iVar16 = *(int *)(this + 0x3568) + 1;
            }
            *(int *)(this + 0x3568) = iVar16;
            (**(code **)(*(long *)this + 0x490))((float)dVar46,this);
            dVar40 = *(double *)(this + 0x3b8);
          }
          lVar17 = *(long *)(this + 0xe00);
          *(double *)(*(long *)(this + 0xdf8) + 0xa70) = dVar40;
          *(undefined8 *)(lVar17 + 0xa70) = *(undefined8 *)(this + 0x3b8);
          if (bVar30 != 0) {
            pvVar31 = *(void **)(this + 0x3078);
            while (pvVar31 != (void *)0x0) {
              std::
              _Rb_tree<std::pair<int,int>,std::pair<std::pair<int,int>const,std::pair<float,float>>,std::_Select1st<std::pair<std::pair<int,int>const,std::pair<float,float>>>,std::less<std::pair<int,int>>,std::allocator<std::pair<std::pair<int,int>const,std::pair<float,float>>>>
              ::_M_erase((_Rb_tree<std::pair<int,int>,std::pair<std::pair<int,int>const,std::pair<float,float>>,std::_Select1st<std::pair<std::pair<int,int>const,std::pair<float,float>>>,std::less<std::pair<int,int>>,std::allocator<std::pair<std::pair<int,int>const,std::pair<float,float>>>>
                          *)(this + 0x3068),*(_Rb_tree_node **)((long)pvVar31 + 0x18));
              pvVar20 = *(void **)((long)pvVar31 + 0x10);
              operator_delete(pvVar31);
              pvVar31 = pvVar20;
            }
            *(undefined8 *)(this + 0x3078) = 0;
            *(GJBaseGameLayer **)(this + 0x3080) = this + 0x3070;
            *(GJBaseGameLayer **)(this + 0x3088) = this + 0x3070;
            *(undefined8 *)(this + 0x3090) = 0;
            pvVar31 = *(void **)(this + 0x1100);
            while (pvVar31 != (void *)0x0) {
              std::
              _Rb_tree<std::tuple<int,int,int>,std::tuple<int,int,int>,std::_Identity<std::tuple<int,int,int>>,std::less<std::tuple<int,int,int>>,std::allocator<std::tuple<int,int,int>>>
              ::_M_erase((_Rb_tree<std::tuple<int,int,int>,std::tuple<int,int,int>,std::_Identity<std::tuple<int,int,int>>,std::less<std::tuple<int,int,int>>,std::allocator<std::tuple<int,int,int>>>
                          *)(this + 0x10f0),*(_Rb_tree_node **)((long)pvVar31 + 0x18));
              pvVar20 = *(void **)((long)pvVar31 + 0x10);
              operator_delete(pvVar31);
              pvVar31 = pvVar20;
            }
            *(undefined8 *)(this + 0x1100) = 0;
            *(GJBaseGameLayer **)(this + 0x1108) = this + 0x10f8;
            *(GJBaseGameLayer **)(this + 0x1110) = this + 0x10f8;
            *(undefined8 *)(this + 0x1118) = 0;
            GJEffectManager::updateSpawnTriggers(*(GJEffectManager **)(this + 0x9a8),(float)dVar41);
          }
          if (*(float *)(this + 0x4c8) != 0.0) {
            updateTimeMod(this,*(float *)(this + 0x4c8),true,(bool)this[0x4cc]);
          }
          (**(code **)(*(long *)this + 0x590))(*(undefined4 *)(this + 0x330),this);
          processCommands(this,(float)dVar46,(bool)this[0x3778],bVar14);
          PlayerObject::resetTouchedRings(*(PlayerObject **)(this + 0xdf8),false);
          if (this[0x412] != (GJBaseGameLayer)0x0) {
            PlayerObject::resetTouchedRings(*(PlayerObject **)(this + 0xe00),false);
          }
          PlayerObject::resetCollisionLog(*(PlayerObject **)(this + 0xdf8),false);
          if (this[0x412] != (GJBaseGameLayer)0x0) {
            PlayerObject::resetCollisionLog(*(PlayerObject **)(this + 0xe00),false);
          }
          GJEffectManager::preCollisionCheck(*(GJEffectManager **)(this + 0x9a8));
          if (bVar30 != 0) {
            pvVar31 = *(void **)(this + 0x1100);
            while (pvVar31 != (void *)0x0) {
              std::
              _Rb_tree<std::tuple<int,int,int>,std::tuple<int,int,int>,std::_Identity<std::tuple<int,int,int>>,std::less<std::tuple<int,int,int>>,std::allocator<std::tuple<int,int,int>>>
              ::_M_erase((_Rb_tree<std::tuple<int,int,int>,std::tuple<int,int,int>,std::_Identity<std::tuple<int,int,int>>,std::less<std::tuple<int,int,int>>,std::allocator<std::tuple<int,int,int>>>
                          *)(this + 0x10f0),*(_Rb_tree_node **)((long)pvVar31 + 0x18));
              pvVar20 = *(void **)((long)pvVar31 + 0x10);
              operator_delete(pvVar31);
              pvVar31 = pvVar20;
            }
            *(undefined8 *)(this + 0x1100) = 0;
            *(GJBaseGameLayer **)(this + 0x1108) = this + 0x10f8;
            *(GJBaseGameLayer **)(this + 0x1110) = this + 0x10f8;
            *(undefined8 *)(this + 0x1118) = 0;
          }
          GVar2 = this[0x412];
          lVar17 = (**(code **)(**(long **)(this + 0xdf8) + 0xc0))(*(long **)(this + 0xdf8));
          fVar49 = *(float *)(lVar17 + 4);
          lVar17 = GameObject::getLastPosition(*(GameObject **)(this + 0xdf8));
          plVar28 = *(long **)(this + 0xdf8);
          fVar49 = fVar49 - *(float *)(lVar17 + 4);
          if ((this[0x32aa] == (GJBaseGameLayer)0x0) &&
             (dVar48 * 16.0 < (double)ABS(fVar49 - *(float *)((long)plVar28 + 0xa84)))) {
            fVar49 = 0.0;
          }
          pfVar18 = (float *)(**(code **)(*plVar28 + 0xc0))(plVar28);
          fVar42 = *pfVar18;
          pfVar18 = (float *)GameObject::getLastPosition(*(GameObject **)(this + 0xdf8));
          lVar17 = *(long *)(this + 0x9a8);
          if (this[0x32aa] == (GJBaseGameLayer)0x0) {
            fVar42 = fVar42 - *pfVar18;
          }
          else {
            fVar42 = 0.0;
            fVar49 = 0.0;
          }
          plVar28 = *(long **)(this + 0xdf8);
          *(float *)(lVar17 + 0x7c0) = fVar42;
          *(float *)(lVar17 + 0x7c4) = fVar49;
          pcVar23 = *(code **)(*plVar28 + 0x160);
          *(float *)(lVar17 + 0x7c8) = -*(float *)(this + 0x4bc);
          *(float *)(lVar17 + 0x7cc) = -*(float *)(this + 0x4c0);
          fVar49 = (float)(*pcVar23)(plVar28);
          plVar28 = *(long **)(this + 0xe00);
          lVar35 = *(long *)(this + 0x9a8);
          pcVar23 = *(code **)(*plVar28 + 0x160);
          *(float *)(lVar17 + 2000) = fVar49 - *(float *)(*(long *)(this + 0xdf8) + 0x9e0);
          fVar49 = (float)(*pcVar23)(plVar28);
          GVar3 = this[0x32aa];
          *(float *)(lVar35 + 0x7d4) = fVar49 - *(float *)(*(long *)(this + 0xe00) + 0x9e0);
          if ((byte)GVar3 < (bVar30 & 1)) {
            GJEffectManager::updateTimers((float)dVar41,*(float *)(this + 0x330));
          }
          GJEffectManager::prepareMoveActions
                    (*(GJEffectManager **)(this + 0x9a8),fVar44,(bool)GVar32);
          processMoveActionsStep(this,fVar44,bVar14);
          GJEffectManager::postMoveActions(*(GJEffectManager **)(this + 0x9a8));
          (**(code **)(*(long *)this + 0x488))(this);
          if (bVar30 == 0) {
            if (this[0x32aa] == (GJBaseGameLayer)0x0) {
LAB_0099e030:
              GVar32 = (GJBaseGameLayer)0x1;
              if (this[0x310c] == (GJBaseGameLayer)0x0) {
                GVar32 = this[0x8ae];
              }
              pPVar21 = *(PlayerObject **)(this + 0xdf8);
              lVar17 = *(long *)(this + 0xe00);
              uVar22 = *(undefined8 *)(pPVar21 + 0x9b0);
              *(undefined8 *)(lVar17 + 0x9a8) = *(undefined8 *)(pPVar21 + 0x9a8);
              *(undefined8 *)(lVar17 + 0x9b0) = uVar22;
              PlayerObject::updateInternalActions(pPVar21,fVar44);
              if (this[0x412] != (GJBaseGameLayer)0x0) {
                PlayerObject::updateInternalActions(*(PlayerObject **)(this + 0xe00),fVar44);
              }
              fVar49 = (float)dVar48;
              (**(code **)(**(long **)(this + 0xdf8) + 0x28))(fVar49,*(long **)(this + 0xdf8));
              pPVar21 = *(PlayerObject **)(this + 0xdf8);
              if ((this[0x8af] == (GJBaseGameLayer)0x0) || (pPVar21[0xa02] == (PlayerObject)0x0)) {
                iVar16 = checkCollisions(this,pPVar21,fVar49,(bool)GVar32);
                if ((iVar16 == 1) &&
                   ((this[0x310c] != (GJBaseGameLayer)0x0 && (this[0x8ae] == (GJBaseGameLayer)0x0)))
                   ) {
                  (**(code **)(*(long *)this + 0x4a0))(this,*(undefined8 *)(this + 0xdf8));
                }
                pPVar21 = *(PlayerObject **)(this + 0xdf8);
              }
              PlayerObject::updateSpecial(pPVar21,fVar44);
              if ((GVar2 != (GJBaseGameLayer)0x0) && (this[0x412] != (GJBaseGameLayer)0x0)) {
                (**(code **)(**(long **)(this + 0xe00) + 0x28))(fVar49,*(long **)(this + 0xe00));
                pPVar21 = *(PlayerObject **)(this + 0xe00);
                if ((this[0x8af] == (GJBaseGameLayer)0x0) || (pPVar21[0xa02] == (PlayerObject)0x0))
                {
                  iVar16 = checkCollisions(this,pPVar21,fVar49,(bool)GVar32);
                  if (((iVar16 == 1) && (this[0x310c] != (GJBaseGameLayer)0x0)) &&
                     (this[0x8ae] == (GJBaseGameLayer)0x0)) {
                    (**(code **)(*(long *)this + 0x4a0))(this,*(undefined8 *)(this + 0xe00));
                  }
                  pPVar21 = *(PlayerObject **)(this + 0xe00);
                }
                PlayerObject::updateSpecial(pPVar21,fVar44);
              }
              *(double *)(this + 0x3c0) =
                   *(double *)(this + 0x3c0) + dVar38 / (double)*(float *)(this + 0x330);
              if (bVar30 != 0) {
                checkSpawnObjects(this);
              }
              plVar33 = *(long **)(this + 0xdf8);
              uVar36 = (**(code **)(*plVar33 + 0x160))(plVar33);
              plVar28 = *(long **)(this + 0xe00);
              *(undefined4 *)(plVar33 + 0x13c) = uVar36;
              uVar36 = (**(code **)(*plVar28 + 0x160))(plVar28);
              *(undefined4 *)(plVar28 + 0x13c) = uVar36;
              PlayerObject::updateRotation(*(PlayerObject **)(this + 0xdf8),fVar45);
              if (this[0x412] != (GJBaseGameLayer)0x0) {
                PlayerObject::updateRotation(*(PlayerObject **)(this + 0xe00),fVar45);
              }
              plVar28 = *(long **)(this + 0xdf8);
              pCVar19 = (CCPoint *)(**(code **)(*plVar28 + 0xc0))(plVar28);
              cocos2d::CCPoint::CCPoint((CCPoint *)local_10,pCVar19);
              cocos2d::CCPoint::operator=((CCPoint *)(plVar28 + 0x13a),(CCPoint *)local_10);
              if (this[0x412] != (GJBaseGameLayer)0x0) {
                plVar28 = *(long **)(this + 0xe00);
                pCVar19 = (CCPoint *)(**(code **)(*plVar28 + 0xc0))(plVar28);
                cocos2d::CCPoint::CCPoint((CCPoint *)local_10,pCVar19);
                cocos2d::CCPoint::operator=((CCPoint *)(plVar28 + 0x13a),(CCPoint *)local_10);
              }
              updateSavePositionObjects();
              uVar36 = getMaxPortalY(this);
              *(undefined4 *)(this + 0x784) = uVar36;
              (**(code **)(*(long *)this + 0x478))(this);
              *(double *)(this + 0x3770) = *(double *)(this + 0x3770) + dVar38;
              if (bVar30 != 0) goto LAB_0099e22c;
            }
          }
          else {
            updateCollisionBlocks(this);
            if (this[0x32aa] == (GJBaseGameLayer)0x0) goto LAB_0099e030;
LAB_0099e22c:
            GJEffectManager::postCollisionCheck(*(GJEffectManager **)(this + 0x9a8));
            checkRepellPlayer(this);
            processStateObjects(this);
            GJGameState::processStateTriggers((GJGameState *)(this + 0x1a8));
          }
          GJGameState::updateTweenActions((GJGameState *)(this + 0x1a8),fVar44);
          updateCamera(this,fVar45);
          (**(code **)(*(long *)this + 0x5e8))(this);
          if (this[0x3250] == (GJBaseGameLayer)0x0) {
            (**(code **)(*(long *)this + 0x610))(this);
          }
          else {
            PlayerObject::updateCheckpointTest(*(PlayerObject **)(this + 0xdf8));
            (**(code **)(*(long *)this + 0x610))(this);
          }
          if (bVar30 == 1) goto LAB_0099e270;
          bVar30 = 1;
        } while( true );
      }
      bVar11 = false;
LAB_0099e474:
      if (this[0x310e] != (GJBaseGameLayer)0x0) {
        updateSpecialLabels(this);
      }
      updateTimerLabels(this);
      updateQueuedLabels(this);
      cocos2d::CCPoint::CCPoint(aCStack_28);
      cocos2d::CCPoint::CCPoint(aCStack_20);
      plVar28 = *(long **)(this + 0xdf8);
      if (*(char *)((long)plVar28 + 0xa02) == '\0') {
        pCVar19 = (CCPoint *)(**(code **)(*plVar28 + 0xc0))(plVar28);
        cocos2d::CCPoint::CCPoint((CCPoint *)local_10,pCVar19);
        cocos2d::CCPoint::operator=((CCPoint *)(plVar28 + 0x14c),(CCPoint *)local_10);
        if (this[0x412] != (GJBaseGameLayer)0x0) {
          plVar28 = *(long **)(this + 0xe00);
          pCVar19 = (CCPoint *)(**(code **)(*plVar28 + 0xc0))(plVar28);
          cocos2d::CCPoint::CCPoint((CCPoint *)local_10,pCVar19);
          cocos2d::CCPoint::operator=((CCPoint *)(plVar28 + 0x14c),(CCPoint *)local_10);
        }
        fVar44 = *(float *)(this + 0x40c);
        if ((fVar44 == 0.0) || (fVar44 == 1.0)) goto LAB_0099e4b0;
        if (*(float *)(this + 0x3264) == -1.0) {
          fVar44 = 1.0 - fVar44;
        }
        cocos2d::CCDirector::sharedDirector();
        bVar14 = true;
        cocos2d::CCDirector::getWinSize();
        pfVar18 = (float *)(**(code **)(**(long **)(this + 0xdf8) + 0xc0))(*(long **)(this + 0xdf8))
        ;
        fVar44 = (local_10[0] / *(float *)(this + 0x1a8) -
                 (*pfVar18 - *(float *)(this + 0x400)) * 2.0) * fVar44;
        pCVar19 = (CCPoint *)
                  (**(code **)(**(long **)(this + 0xdf8) + 0xc0))(*(long **)(this + 0xdf8));
        cocos2d::CCPoint::CCPoint(aCStack_18,fVar44,0.0);
        cocos2d::CCPoint::operator+(pCVar19,aCStack_18);
        cocos2d::CCPoint::operator=(aCStack_28,(CCPoint *)local_10);
        if (this[0x412] != (GJBaseGameLayer)0x0) {
          pCVar19 = (CCPoint *)
                    (**(code **)(**(long **)(this + 0xe00) + 0xc0))(*(long **)(this + 0xe00));
          cocos2d::CCPoint::CCPoint(aCStack_18,fVar44,0.0);
          cocos2d::CCPoint::operator+(pCVar19,aCStack_18);
          cocos2d::CCPoint::operator=(aCStack_20,(CCPoint *)local_10);
        }
      }
      else {
LAB_0099e4b0:
        bVar14 = false;
      }
      fVar44 = *(float *)(this + 0x520);
      this[0x51d] = (GJBaseGameLayer)(0.0 < fVar44);
      if (0.0 < fVar44) {
        *(float *)(this + 0x520) = (float)((double)fVar44 - local_58);
      }
      fVar44 = (float)local_58;
      GJEffectManager::updateEffects(*(GJEffectManager **)(this + 0x9a8),fVar44);
      PlayerObject::updateEffects(fVar44);
      PlayerObject::updateEffects(fVar44);
      updateGradientLayers(this);
      updateShaderLayer(this,fVar44);
      if ((bVar14) &&
         ((**(code **)(**(long **)(this + 0xdf8) + 0xb8))(*(long **)(this + 0xdf8),aCStack_28),
         this[0x412] != (GJBaseGameLayer)0x0)) {
        (**(code **)(**(long **)(this + 0xe00) + 0xb8))(*(long **)(this + 0xe00),aCStack_20);
      }
      (**(code **)(*(long *)this + 0x470))(fVar44,this);
      updateGuideArt(this);
      updateProximityVolumeEffects(this);
      updateAudioVisualizer(this);
      cVar15 = isFlipping(this);
      if ((cVar15 == '\0') && (this[0x411] != (GJBaseGameLayer)0x0)) {
        flipFinished(this);
      }
      if ((float)((double)*(float *)(this + 0x3694) + local_58) < 1.0) {
        *(float *)(this + 0x3694) = (float)((double)*(float *)(this + 0x3694) + local_58);
      }
      else {
        *(undefined4 *)(this + 0x3694) = 0;
        if (*(GJBaseGameLayer **)(this + 0x838) != (GJBaseGameLayer *)0x0) {
          pGVar29 = *(GJBaseGameLayer **)(this + 0x838);
          do {
            while( true ) {
              this_00 = (FMODAudioEngine *)FMODAudioEngine::sharedEngine();
              cVar15 = FMODAudioEngine::isMusicPlaying(this_00,*(int *)(pGVar29 + 8));
              if (cVar15 == '\0') break;
              pGVar29 = *(GJBaseGameLayer **)pGVar29;
              if (pGVar29 == (GJBaseGameLayer *)0x0) goto LAB_0099e5b4;
            }
            uVar26 = *(ulong *)(this + 0x830);
            lVar17 = *(long *)(this + 0x828);
            uVar4 = 0;
            if (uVar26 != 0) {
              uVar4 = (ulong)(long)*(int *)(pGVar29 + 8) / uVar26;
            }
            lVar35 = (long)*(int *)(pGVar29 + 8) - uVar4 * uVar26;
            pGVar24 = *(GJBaseGameLayer **)(lVar17 + lVar35 * 8);
            pGVar34 = pGVar24;
            while (pGVar29 != *(GJBaseGameLayer **)pGVar34) {
              pGVar34 = *(GJBaseGameLayer **)pGVar34;
            }
            lVar25 = *(long *)pGVar29;
            if (pGVar24 == pGVar34) {
              if (lVar25 == 0) {
                pGVar24 = pGVar34;
              }
              else {
                uVar4 = 0;
                if (uVar26 != 0) {
                  uVar4 = (ulong)(long)*(int *)(lVar25 + 8) / uVar26;
                }
                lVar27 = (long)*(int *)(lVar25 + 8) - uVar4 * uVar26;
                if (lVar35 == lVar27) goto LAB_0099e64c;
                *(GJBaseGameLayer **)(lVar17 + lVar27 * 8) = pGVar34;
                lVar17 = *(long *)(this + 0x828);
                pGVar24 = *(GJBaseGameLayer **)(lVar17 + lVar35 * 8);
              }
              if (pGVar24 == this + 0x838) {
                *(long *)(this + 0x838) = lVar25;
              }
              *(undefined8 *)(lVar17 + lVar35 * 8) = 0;
              lVar25 = *(long *)pGVar29;
            }
            else if (lVar25 != 0) {
              uVar4 = 0;
              if (uVar26 != 0) {
                uVar4 = (ulong)(long)*(int *)(lVar25 + 8) / uVar26;
              }
              lVar27 = (long)*(int *)(lVar25 + 8) - uVar4 * uVar26;
              if (lVar35 != lVar27) {
                *(GJBaseGameLayer **)(lVar17 + lVar27 * 8) = pGVar34;
                lVar25 = *(long *)pGVar29;
              }
            }
LAB_0099e64c:
            pvVar31 = *(void **)(pGVar29 + 0x10);
            *(long *)pGVar34 = lVar25;
            pGVar34 = *(GJBaseGameLayer **)pGVar29;
            if (pvVar31 != (void *)0x0) {
              operator_delete(pvVar31);
            }
            operator_delete(pGVar29);
            *(long *)(this + 0x840) = *(long *)(this + 0x840) + -1;
            pGVar29 = pGVar34;
          } while (pGVar34 != (GJBaseGameLayer *)0x0);
        }
      }
LAB_0099e5b4:
      this[0x31e1] = (GJBaseGameLayer)0x0;
      *(undefined8 *)(this + 0x3770) = uVar37;
      this[0x3778] = (GJBaseGameLayer)0x0;
      if (bVar11) {
        (**(code **)(*(long *)this + 0x28))(0,this);
      }
      goto LAB_0099d90c;
    }
  }
  fVar44 = (float)local_58;
  *(double *)(this + 0x3c8) = *(double *)(this + 0x3c8) + dVar43;
  *(double *)(this + 0x3b8) = *(double *)(this + 0x3b8) + local_58;
  GJEffectManager::updateEffects(*(GJEffectManager **)(this + 0x9a8),fVar44);
  PlayerObject::updateEffects(fVar44);
  PlayerObject::updateEffects(fVar44);
  updateGradientLayers(this);
  updateShaderLayer(this,fVar44);
  (**(code **)(*(long *)this + 0x470))(fVar44,this);
  updateGuideArt(this);
  updateAudioVisualizer(this);
  uVar37 = cocos2d::JniHelper::getPlatformTimestamp();
  *(undefined8 *)(this + 0x3770) = uVar37;
LAB_0099d90c:
  if (local_8 != *(long *)PTR___stack_chk_guard_0132a970) {
                    /* WARNING: Subroutine does not return */
    __stack_chk_fail();
  }
  return;
LAB_0099e270:
  if (0.0 < *(float *)(this + 0x334)) {
    (**(code **)(*(long *)this + 0x588))(this);
    (**(code **)(*(long *)this + 0x590))(*(undefined4 *)(this + 0x330),this);
  }
  if ((*(float *)(this + 0x330) != local_5c) && (iVar16 = (local_60 - local_38) + -1, 0 < iVar16)) {
    local_38 = local_60;
    bVar11 = true;
    dVar38 = (double)(float)((double)iVar16 * dVar41);
    local_58 = local_58 - dVar38;
    *(double *)(this + 0x32b0) = *(double *)(this + 0x32b0) + dVar38;
  }
  local_38 = local_38 + 1;
  if (local_60 <= local_38) goto LAB_0099e474;
  local_5c = *(float *)(this + 0x330);
  goto LAB_0099dc64;
}


/* END FUNCTION 0099d808 */


/* SOURCE: Dropbox extraction part-00036.c */
/* ===== 0073f4d8 update ===== */
/* ABI signature: undefined __thiscall update(PlayerObject * this, float param_1) */

/* PlayerObject::update(float) */

void __thiscall PlayerObject::update(PlayerObject *this,float param_1)

{
  PlayerObject PVar1;
  bool bVar2;
  float fVar3;
  char cVar4;
  undefined4 uVar5;
  int iVar6;
  CCPoint *pCVar7;
  CCPoint *pCVar8;
  long lVar9;
  long *plVar10;
  CCTextureCache *this_00;
  undefined8 uVar11;
  CCFiniteTimeAction *pCVar12;
  CCAction *pCVar13;
  undefined8 uVar14;
  undefined8 uVar15;
  undefined8 uVar16;
  int *piVar17;
  HardStreak *pHVar18;
  code *pcVar19;
  float fVar20;
  double dVar21;
  float fVar22;
  float fVar23;
  float fVar24;
  double dVar25;
  double dVar26;
  double dVar27;
  CCPoint aCStack_18 [8];
  CCPoint local_10;
  undefined1 uStack_f;
  undefined1 uStack_e;
  undefined1 uStack_d;
  undefined4 uStack_c;
  long local_8;
  
  local_8 = *(long *)PTR___stack_chk_guard_0132a970;
  if (0.0 <= *(double *)(this + 0x7e8)) {
    dVar25 = (*(double *)(this + 0xa70) - *(double *)(this + 0x7e8)) -
             (double)*(float *)(this + 0x7f4);
    if ((double)*(float *)(this + 0x7f0) <= dVar25) {
      pcVar19 = *(code **)(*(long *)this + 0x3b0);
      *(undefined8 *)(this + 0x7e8) = 0xbff0000000000000;
      (*pcVar19)(this,this + 0x952);
      setSecondColor(this,this + 0x955);
    }
    else if (0.0 < dVar25) {
      pcVar19 = *(code **)(*(long *)this + 0x3b0);
      uVar5 = GameToolbox::multipliedColorValue
                        ((float)(dVar25 / (double)*(float *)(this + 0x7f0)),
                         *(undefined8 *)(this + 0x7f8),*(undefined8 *)(this + 0x952));
      local_10 = SUB41(uVar5,0);
      uStack_f = (undefined1)((uint)uVar5 >> 8);
      uStack_e = (undefined1)((uint)uVar5 >> 0x10);
      (*pcVar19)(this,&local_10);
      uVar5 = GameToolbox::multipliedColorValue
                        ((float)(dVar25 / (double)*(float *)(this + 0x7f0)),
                         *(undefined8 *)(this + 0x7fb),*(undefined8 *)(this + 0x955));
      uStack_f = (undefined1)((uint)uVar5 >> 8);
      uStack_e = (undefined1)((uint)uVar5 >> 0x10);
      local_10 = SUB41(uVar5,0);
      setSecondColor(this,&local_10);
    }
  }
  dVar25 = DAT_00740200;
  if (*(double *)(this + 0x978) <= DAT_00740200) {
    if (*(double *)(this + 0x978) < DAT_00740208) {
      *(double *)(this + 0x978) = DAT_00740208;
    }
  }
  else {
    *(double *)(this + 0x978) = DAT_00740200;
  }
  if (this[0xb40] != (PlayerObject)0x0) {
    if (*(double *)(this + 0xac8) <= dVar25) {
      if (*(double *)(this + 0xac8) < DAT_00740208) {
        *(double *)(this + 0xac8) = DAT_00740208;
      }
    }
    else {
      *(double *)(this + 0xac8) = dVar25;
    }
  }
  if (this[0x998] != (PlayerObject)0x0) goto LAB_0073f60c;
  pCVar7 = (CCPoint *)GameObject::getLastPosition((GameObject *)this);
  pCVar8 = (CCPoint *)(**(code **)(*(long *)this + 0xc0))(this);
  cocos2d::ccpDistance(pCVar7,pCVar8);
  pCVar7 = (CCPoint *)(**(code **)(*(long *)this + 0xc0))(this);
  cocos2d::CCPoint::operator=((CCPoint *)(this + 0x4b8),pCVar7);
  *(undefined4 *)(this + 0xa84) = 0;
  fVar22 = DAT_007401f8;
  if (this[0xa02] == (PlayerObject)0x0) {
    fVar23 = param_1 * DAT_007401f8;
    updateJump(this,fVar23);
    fVar24 = DAT_007401f4;
    if (*(int *)(this + 0xb58) < 1) {
      fVar22 = DAT_00740218;
LAB_0073fba0:
      if (this[0x9bc] != (PlayerObject)0x0) {
LAB_0073ffa4:
        setYVelocity(0.0,(int)this);
      }
      dVar25 = (double)fVar23 * *(double *)(this + 0x978);
      if (this[0xb40] != (PlayerObject)0x0) {
        updateMove(this,fVar23);
      }
    }
    else {
      if (this[0x991] == (PlayerObject)0x0) {
        if (this[0x992] == (PlayerObject)0x0) {
          if (this[0x99c] == (PlayerObject)0x0) {
            if ((this[0x993] == (PlayerObject)0x0) && (this[0x996] == (PlayerObject)0x0)) {
              if (this[0x995] == (PlayerObject)0x0) {
                fVar22 = 1.0;
              }
            }
            else {
              fVar22 = DAT_007401f0;
            }
          }
          else {
            fVar22 = DAT_007401f4;
          }
          if ((*(float *)(this + 0x9c8) != 1.0) && (this[0x99c] != (PlayerObject)0x0)) {
            fVar22 = DAT_007401e0;
          }
        }
        else if (*(float *)(this + 0x9c8) == 1.0) {
          fVar22 = DAT_007401e4;
        }
        else {
          fVar22 = DAT_007401d8;
        }
      }
      else if (*(float *)(this + 0x9c8) == 1.0) {
        fVar22 = DAT_007401d4;
      }
      else {
        fVar22 = DAT_007401dc;
      }
      dVar25 = (double)(fVar23 * *(float *)(this + 0xb60) * fVar22);
      addToYVelocity(dVar25,(int)this);
      if (dVar25 != 0.0) {
        this[0x92a] = (PlayerObject)0x1;
      }
      if (this[0x997] == (PlayerObject)0x0) {
        if (0.0 < dVar25) goto LAB_0073fff4;
      }
      else if (dVar25 < 0.0) {
LAB_0073fff4:
        *(double *)(this + 0x810) = *(double *)(this + 0x810) + (dVar25 / DAT_00740210) * 1.5;
      }
      if (this[0xb40] != (PlayerObject)0x0) {
        *(double *)(this + 0xac8) =
             *(double *)(this + 0xac8) + (double)(*(float *)(this + 0xb5c) * fVar23);
        if (*(float *)(this + 0xb5c) != 0.0) {
          this[0xb64] = (PlayerObject)0x1;
        }
        cVar4 = isInNormalMode(this);
        fVar22 = DAT_00740218;
        if ((cVar4 == '\0') || (this[0x708] != (PlayerObject)0x0)) {
        }
        else if (DAT_00740218 < ABS(*(float *)(this + 0xb5c))) {
          runNormalRotation(this,true,1.0);
        }
        goto LAB_0073fba0;
      }
      fVar22 = DAT_00740218;
      if (this[0x9bc] != (PlayerObject)0x0) goto LAB_0073ffa4;
      dVar25 = (double)fVar23 * *(double *)(this + 0x978);
    }
    dVar21 = (double)getCurrentXVelocity(this);
    dVar21 = (double)param_1 * dVar21;
    dVar26 = dVar21;
    if (this[0x994] == (PlayerObject)0x0) {
      if (this[0x9bc] != (PlayerObject)0x0) goto LAB_0073fbdc;
    }
    else if (this[0x9bc] == (PlayerObject)0x0) {
      iVar6 = flipMod(this);
      if (this[0x95d] == (PlayerObject)0x0) {
        dVar25 = -1.0;
      }
      else {
        dVar25 = 1.0;
      }
      dVar25 = ABS(dVar21) * (double)iVar6 * dVar25;
      if (*(float *)(this + 0x9c8) != 1.0) {
        dVar25 = dVar25 + dVar25;
      }
    }
    else {
LAB_0073fbdc:
      if (this[0xb40] == (PlayerObject)0x0) {
        dVar25 = dVar21 * *(double *)(this + 0x560);
      }
      else {
        dVar25 = (double)fVar23 * *(double *)(this + 0x560);
        *(double *)(this + 0xac8) = *(double *)(this + 0x558);
        *(double *)(this + 0x978) = *(double *)(this + 0x560);
        dVar26 = (double)fVar23 * *(double *)(this + 0x558);
      }
    }
    fVar23 = (float)dVar25;
    *(float *)(this + 0xa84) = fVar23;
    if ((this[0x99a] != (PlayerObject)0x0) && (this[0xb40] == (PlayerObject)0x0)) {
      dVar26 = -dVar26;
    }
    dVar27 = dVar26 + *(double *)(this + 0x9b0);
    if (this[0x99b] != (PlayerObject)0x0) {
      fVar23 = (float)(dVar26 + *(double *)(this + 0x9b0));
      dVar27 = dVar25;
    }
    pcVar19 = *(code **)(*(long *)this + 0xb8);
    pCVar7 = (CCPoint *)(**(code **)(*(long *)this + 0xc0))(this);
    cocos2d::CCPoint::CCPoint(aCStack_18,(float)dVar27,fVar23);
    cocos2d::CCPoint::operator+(pCVar7,aCStack_18);
    (*pcVar19)(this,&local_10);
    dVar25 = *(double *)(this + 0x9a8);
    *(undefined8 *)(this + 0x9b0) = 0;
    if (dVar25 != 0.0) {
      dVar26 = dVar21 * DAT_00740220;
      if (ABS(dVar25) < dVar21 * DAT_00740220) {
        dVar26 = ABS(dVar25);
      }
      if (dVar25 <= 0.0) {
        dVar26 = -dVar26;
      }
      *(double *)(this + 0x9b0) = dVar26;
      *(double *)(this + 0x9a8) = dVar25 - dVar26;
    }
  }
  else {
    fVar22 = DAT_00740218;
    fVar24 = DAT_007401f4;
  }
  cVar4 = isFlying(this);
  if (cVar4 == '\0') {
    if (((((this[0x9e4] == (PlayerObject)0x0) || (cVar4 = levelFlipping(this), cVar4 != '\0')) ||
         (this[0xa02] != (PlayerObject)0x0)) || (this[0x70b] != (PlayerObject)0x0)) ||
       ((this[0xb40] != (PlayerObject)0x0 && (ABS(*(double *)(this + 0xac8)) <= 2.5)))) {
      if ((this[0x7c6] != (PlayerObject)0x0) &&
         (lVar9 = cocos2d::CCNode::getActionByTag((CCNode *)this,3), lVar9 == 0)) {
        pCVar12 = (CCFiniteTimeAction *)cocos2d::CCDelayTime::create(DAT_00740228);
        uVar11 = cocos2d::CCCallFunc::create
                           ((CCCallFunc *)this,(CCObject *)PTR_deactivateParticle_0132c9a0,
                            (_func_void *)0x0);
        pCVar13 = (CCAction *)cocos2d::CCSequence::create(pCVar12,uVar11,0);
        (**(code **)(*(long *)pCVar13 + 0x48))(pCVar13,3);
        cocos2d::CCNode::runAction((CCNode *)this,pCVar13);
      }
    }
    else {
      if (this[0x7c6] == (PlayerObject)0x0) {
        cocos2d::CCParticleSystem::resumeSystem(*(CCParticleSystem **)(this + 0x890));
      }
      this[0x7c6] = (PlayerObject)0x1;
      cocos2d::CCNode::stopActionByTag((CCNode *)this,3);
    }
  }
  else {
    if (this[0x991] != (PlayerObject)0x0) {
      if (((this[0x95d] == (PlayerObject)0x0) || (cVar4 = levelFlipping(this), cVar4 != '\0')) ||
         (this[0x70b] != (PlayerObject)0x0)) {
        if (this[0x7c7] == (PlayerObject)0x0) {
          this[0x7c7] = (PlayerObject)0x0;
        }
        else {
          cocos2d::CCParticleSystem::stopSystem(*(CCParticleSystem **)(this + 0x8a0));
          this[0x7c7] = (PlayerObject)0x0;
        }
      }
      else {
        if (this[0x7c7] == (PlayerObject)0x0) {
          cocos2d::CCParticleSystem::resumeSystem(*(CCParticleSystem **)(this + 0x8a0));
        }
        this[0x7c7] = (PlayerObject)0x1;
      }
    }
    if ((this[0x994] == (PlayerObject)0x0) && (this[0x9e4] != (PlayerObject)0x0)) {
      if (this[0x997] == (PlayerObject)0x0) {
        if (-1.0 < *(double *)(this + 0x978)) goto LAB_0073f944;
      }
      else if (*(double *)(this + 0x978) < 1.0) {
LAB_0073f944:
        if (((this[0xa02] == (PlayerObject)0x0) && (this[0x70b] == (PlayerObject)0x0)) &&
           (((this[0xb40] == (PlayerObject)0x0 ||
             (((this[0xad1] != (PlayerObject)0x0 || (this[0xad0] != (PlayerObject)0x0)) ||
              (this[0xb29] != (PlayerObject)0x0)))) || (this[0xb2a] != (PlayerObject)0x0)))) {
          cocos2d::CCParticleSystem::resumeSystem(*(CCParticleSystem **)(this + 0x8a8));
          goto LAB_0073f6e4;
        }
      }
    }
    cocos2d::CCParticleSystem::stopSystem(*(CCParticleSystem **)(this + 0x8a8));
  }
LAB_0073f6e4:
  pHVar18 = *(HardStreak **)(this + 0x790);
  PVar1 = this[0x7c4];
  *(float *)(pHVar18 + 0x1b4) = fVar24 + DAT_0074022c * (*(float *)(this + 0xa7c) - fVar22);
  if (PVar1 != (PlayerObject)0x0) {
    if (this[0x99a] == (PlayerObject)0x0) {
      lVar9 = GameManager::sharedState();
      HardStreak::clearBehindXPos(pHVar18,*(float *)(*(long *)(lVar9 + 0x1d8) + 0x50c));
    }
    else {
      cocos2d::CCDirector::sharedDirector();
      cocos2d::CCDirector::getWinSize();
      pHVar18 = *(HardStreak **)(this + 0x790);
      fVar23 = (float)CONCAT13(uStack_d,CONCAT12(uStack_e,CONCAT11(uStack_f,local_10)));
      lVar9 = GameManager::sharedState();
      fVar20 = *(float *)(*(long *)(lVar9 + 0x1d8) + 0x50c);
      lVar9 = GameManager::sharedState();
      HardStreak::clearAboveXPos
                (pHVar18,fVar20 + fVar23 / *(float *)(*(long *)(lVar9 + 0x1d8) + 0x1a8));
    }
  }
  plVar10 = *(long **)(this + 0xc08);
  if (plVar10 != (long *)0x0) {
    if ((((this[0x995] == (PlayerObject)0x0) || (this[0x95d] == (PlayerObject)0x0)) ||
        ((this[0x974] != (PlayerObject)0x0 ||
         ((this[0x9f4] == (PlayerObject)0x0 || (*(double *)(this + 0x810) <= DAT_00740230)))))) ||
       (1.5 <= *(double *)(this + 0x810))) {
      cVar4 = (**(code **)(*plVar10 + 0x150))();
      if ((cVar4 != '\0') &&
         (lVar9 = cocos2d::CCNode::getActionByTag(*(CCNode **)(this + 0xc08),9), lVar9 == 0)) {
        cocos2d::CCNode::stopAllActions(*(CCNode **)(this + 0xc08));
        pCVar12 = (CCFiniteTimeAction *)cocos2d::CCScaleTo::create(DAT_00740260,DAT_00740238,fVar22)
        ;
        uVar11 = cocos2d::CCHide::create();
        pCVar13 = (CCAction *)cocos2d::CCSequence::create(pCVar12,uVar11,0);
        (**(code **)(*(long *)pCVar13 + 0x48))(pCVar13,9);
        cocos2d::CCNode::runAction(*(CCNode **)(this + 0xc08),pCVar13);
        cocos2d::CCParticleSystem::stopSystem(*(CCParticleSystem **)(this + 0x8b8));
      }
    }
    else {
      cVar4 = (**(code **)(*plVar10 + 0x150))();
      if (cVar4 == '\0') {
        cocos2d::CCNode::stopAllActions(*(CCNode **)(this + 0xc08));
        (**(code **)(**(long **)(this + 0xc08) + 0xa0))(fVar22,*(long **)(this + 0xc08));
        (**(code **)(**(long **)(this + 0xc08) + 0x148))(*(long **)(this + 0xc08),1);
        fVar23 = DAT_00740238;
        fVar22 = DAT_007401f8;
        pCVar12 = (CCFiniteTimeAction *)
                  cocos2d::CCScaleTo::create(DAT_00740238,DAT_0074023c,DAT_007401f8);
        fVar20 = DAT_00740244;
        uVar11 = cocos2d::CCScaleTo::create(fVar23,DAT_00740240,DAT_00740244);
        fVar3 = DAT_00740248;
        uVar14 = cocos2d::CCScaleTo::create(fVar23,DAT_00740248,fVar22);
        uVar15 = cocos2d::CCScaleTo::create(fVar23,fVar22,fVar20);
        uVar16 = cocos2d::CCScaleTo::create(fVar23,fVar3,fVar22);
        pCVar13 = (CCAction *)cocos2d::CCSequence::create(pCVar12,uVar11,uVar14,uVar15,uVar16,0);
        cocos2d::CCNode::runAction(*(CCNode **)(this + 0xc08),pCVar13);
        cocos2d::CCParticleSystem::resumeSystem(*(CCParticleSystem **)(this + 0x8b8));
      }
    }
  }
  if ((((this[0x995] == (PlayerObject)0x0) || (this[0x95d] == (PlayerObject)0x0)) ||
      (this[0x974] != (PlayerObject)0x0)) ||
     (((this[0x9f4] == (PlayerObject)0x0 || (*(double *)(this + 0x810) <= DAT_00740250)) ||
      ((1.5 <= *(double *)(this + 0x810) || (this[0x70b] != (PlayerObject)0x0)))))) {
    cVar4 = (**(code **)(**(long **)(this + 0x8b8) + 0x4e0))(*(long **)(this + 0x8b8));
    if (cVar4 != '\0') {
      cocos2d::CCParticleSystem::stopSystem(*(CCParticleSystem **)(this + 0x8b8));
    }
  }
  else {
    cVar4 = (**(code **)(**(long **)(this + 0x8b8) + 0x4e0))(*(long **)(this + 0x8b8));
    if (cVar4 == '\0') {
      cocos2d::CCParticleSystem::resumeSystem(*(CCParticleSystem **)(this + 0x8b8));
    }
  }
  lVar9 = *(long *)(this + 0x710);
  this[0x888] = (PlayerObject)0x0;
  if (lVar9 == 0) {
LAB_0073f80c:
    if (this[0x9bc] == (PlayerObject)0x0) goto LAB_0073f814;
LAB_0073f9c8:
    updateDashAnimation(this);
    PVar1 = this[0x99c];
  }
  else {
    if (this[0x995] != (PlayerObject)0x0) {
      lVar9 = (**(code **)(**(long **)(*(long *)(this + 0x878) + 0x2d0) + 0xc0))
                        (*(long **)(*(long *)(this + 0x878) + 0x2d0));
      fVar23 = *(float *)(lVar9 + 4);
      fVar22 = 7.0;
LAB_0073f7e8:
      cocos2d::CCPoint::CCPoint(aCStack_18,0.0,fVar22 + fVar24 * fVar23);
      lVar9 = *(long *)(this + 0x710);
      cocos2d::CCPoint::CCPoint(&local_10,aCStack_18);
      cocos2d::CCPoint::operator=((CCPoint *)(lVar9 + 0x184),&local_10);
      goto LAB_0073f80c;
    }
    if (this[0x996] != (PlayerObject)0x0) {
      lVar9 = (**(code **)(**(long **)(*(long *)(this + 0x880) + 0x2d0) + 0xc0))
                        (*(long **)(*(long *)(this + 0x880) + 0x2d0));
      fVar23 = *(float *)(lVar9 + 4);
      fVar22 = 2.0;
      goto LAB_0073f7e8;
    }
    cocos2d::CCPoint::CCPoint(&local_10,(CCPoint *)&DAT_01342030);
    cocos2d::CCPoint::operator=((CCPoint *)(lVar9 + 0x184),&local_10);
    if (this[0x9bc] != (PlayerObject)0x0) goto LAB_0073f9c8;
LAB_0073f814:
    PVar1 = this[0x99c];
  }
  if (PVar1 != (PlayerObject)0x0) {
    plVar10 = *(long **)(this + 0x8c8);
    pcVar19 = *(code **)(*plVar10 + 0x3e0);
    fVar20 = (float)(**(code **)(*(long *)this + 0x160))(this);
    fVar24 = DAT_0074025c;
    fVar22 = DAT_00740258;
    fVar23 = 0.0;
    if (this[0x99a] != (PlayerObject)0x0) {
      fVar23 = DAT_007401e8;
    }
    (*pcVar19)(((DAT_00740258 - fVar20) - DAT_0074025c) + fVar23,plVar10);
    plVar10 = *(long **)(this + 0x8d0);
    pcVar19 = *(code **)(*plVar10 + 0x3e0);
    fVar20 = (float)(**(code **)(*(long *)this + 0x160))(this);
    fVar23 = 0.0;
    if (this[0x99a] != (PlayerObject)0x0) {
      fVar23 = DAT_007401ec;
    }
    (*pcVar19)(((-fVar20 - fVar22) - fVar24) + fVar23,plVar10);
  }
  updateJumpVariables(this);
  updateStateVariables(this);
  plVar10 = *(long **)(this + 0x788);
  if (plVar10 != (long *)0x0) {
    pcVar19 = *(code **)(*plVar10 + 1000);
    this_00 = (CCTextureCache *)cocos2d::CCTextureCache::sharedTextureCache();
    getFrameForStreak(&local_10,(float)*(double *)(this + 0xa70),*(undefined4 *)(this + 0x904));
                    /* try { // try from 0073f864 to 0073f873 has its CatchHandler @ 007401a8 */
    uVar11 = cocos2d::CCTextureCache::addImage
                       (this_00,(char *)CONCAT44(uStack_c,CONCAT13(uStack_d,CONCAT12(uStack_e,
                                                  CONCAT11(uStack_f,local_10)))),false);
    (*pcVar19)(plVar10,uVar11);
    lVar9 = CONCAT44(uStack_c,CONCAT13(uStack_d,CONCAT12(uStack_e,CONCAT11(uStack_f,local_10))));
    if ((undefined *)(lVar9 + -0x18) != PTR_DAT_0132efe8) {
      if (PTR_pthread_create_0132c8e8 == (undefined *)0x0) {
        iVar6 = *(int *)(lVar9 + -8);
        *(int *)(lVar9 + -8) = iVar6 + -1;
      }
      else {
        piVar17 = (int *)(lVar9 + -8);
        do {
          iVar6 = *piVar17;
          cVar4 = '\x01';
          bVar2 = (bool)ExclusiveMonitorPass(piVar17,0x10);
          if (bVar2) {
            *piVar17 = iVar6 + -1;
            cVar4 = ExclusiveMonitorsStatus();
          }
        } while (cVar4 != '\0');
      }
      if (iVar6 < 1) {
        operator_delete((undefined *)(lVar9 + -0x18));
      }
    }
  }
  if (((this[0xb40] != (PlayerObject)0x0) && (this[0x9bc] != (PlayerObject)0x0)) &&
     ((*(long *)(this + 0x578) != 0 &&
      ((fVar22 = *(float *)(*(long *)(this + 0x578) + 0x728), 0.0 < fVar22 &&
       ((double)fVar22 < *(double *)(this + 0xa70) - *(double *)(this + 0x570))))))) {
    stopDashing(this);
    this[0x95d] = (PlayerObject)0x0;
  }
LAB_0073f60c:
  if (local_8 != *(long *)PTR___stack_chk_guard_0132a970) {
                    /* WARNING: Subroutine does not return */
    __stack_chk_fail();
  }
  return;
}


/* END FUNCTION 0073f4d8 */

