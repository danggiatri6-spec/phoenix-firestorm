#!/usr/bin/env python3
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]


def extract_body(text, sig):
    idx = text.find(sig)
    assert idx >= 0, sig
    brace = text.index("{", idx)
    depth = 0
    for i in range(brace, len(text)):
        if text[i] == "{": depth += 1
        elif text[i] == "}":
            depth -= 1
            if depth == 0: return text[brace:i + 1]
    raise AssertionError(sig)


def main():
    pipe = (ROOT / "indra/newview/pipeline.cpp").read_text()
    geom_def = extract_body(pipe, "void LLPipeline::renderGeomDeferred(")
    assert "inRealmSkipNativePool" in geom_def
    assert "renderWorldPass(" in geom_def
    assert "!gCubeSnapshot && !sRenderingHUDs" in geom_def

    geom_post = extract_body(pipe, "void LLPipeline::renderGeomPostDeferred(")
    assert "inRealmSkipNativePool" in geom_post
    assert "inRealmNativeWaterVisible()" in geom_post and "doWaterExclusionMask()" in geom_post
    assert "renderPostAlphaPass(" in geom_post

    mv = extract_body(pipe, "void LLPipeline::markVisible(")
    assert "shouldRenderObject(mv_vobj)" in mv and "shouldRenderAvatar(mv_av)" in mv

    disp = (ROOT / "indra/newview/llviewerdisplay.cpp").read_text()
    assert "inrealm_bridge.ensureRuntimeInitialized()" in disp

    chat = (ROOT / "indra/newview/fsnearbychathub.cpp").read_text()
    assert "is_inrealm_slash_cmd(utf8_out_text)" in chat
    assert "instanceExists()" in chat  # channel 88 non-created still guarded

    bridge = (ROOT / "hybridworld/inrealm_mode/inrealm_sl_host_bridge.cpp").read_text()
    bounds = extract_body(bridge, "bool InRealmSlHostBridge::shouldRenderObjectBoundsAgent(")
    fail_region = bounds[bounds.find("!region || !agent_parcel"):]
    assert "return false;" in fail_region[:260]
    assert "obj->isHUDAttachment()" in extract_body(bridge, "bool InRealmSlHostBridge::shouldRenderObject(")
    sd = extract_body(bridge, "void InRealmSlHostBridge::shutdown()")
    assert 'controller_.onParcelChanged("", -1, false, "")' in sd

    pf = (ROOT / "hybridworld/inrealm_mode/inrealm_parcel_filter.cpp").read_text()
    inside = extract_body(pf, "bool InRealmParcelFilter::isInsideActiveParcel(")
    assert "return false;" in inside  # fail-closed on unresolved

    al = (ROOT / "hybridworld/inrealm_mode/inrealm_asset_loader.cpp").read_text()
    assert "EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr) == 1" in al
    assert "EVP_DigestFinal_ex(ctx, digest, &len) == 1" in al
    hm = extract_body(al, "bool InRealmAssetLoader::decodeHeightmapPng(")
    assert hm.find("validateHeightmapPngHeader") < hm.find("allocateData")
    sm = extract_body(al, "bool InRealmAssetLoader::decodeSplatmapPng(")
    assert sm.find("validateSplatmapPngHeader") < sm.find("allocateData")
    wj = extract_body(al, "bool InRealmAssetLoader::parseWaterJson(")
    assert "out_water = tmp;" in wj and "isFiniteInRange" in wj

    sb = (ROOT / "hybridworld/inrealm_mode/inrealm_scene_builder.cpp").read_text()
    assert sb.count("validateLoadedGlbModel(model") == 2  # cloud + local loaders

    print("InRealm lifecycle/pipeline/asset source guards OK")


if __name__ == "__main__":
    sys.exit(main())
