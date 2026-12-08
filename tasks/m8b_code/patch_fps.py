#!/usr/bin/env python3
"""Generate a reviewable patch for pinned a53a8cb. No writes by default.
Use --apply after checking output. Fails closed on missing/ambiguous anchors.
"""
from pathlib import Path
import argparse, difflib, subprocess
PIN='a53a8cbb4e02367c9f4610522872c1d837c10896'
HERE=Path(__file__).resolve().parent
# Each anchor must match the inspected commit exactly. No global regex rewrites.
RULES={
'src/scene/Camera.hpp':[
('    static glm::mat4 projection(float aspect);','    static glm::mat4 projection(float aspect, float verticalFovDegrees = 52.0f);\n    void setVerticalFov(float degrees);\n    glm::mat4 projectionForView(float aspect) const { return projection(aspect, verticalFov_); }'),
('    float yaw_{glm::radians(-120.0f)};','    float verticalFov_{52.0f};\n    float yaw_{glm::radians(-120.0f)};')],
'src/scene/Camera.cpp':[
('glm::mat4 Camera::projection(float aspect) {\n    glm::mat4 matrix = glm::perspectiveRH_ZO(glm::radians(52.0f), aspect, 0.25f, 120.0f);',
 'void Camera::setVerticalFov(float degrees) {\n    if (!std::isfinite(degrees) || degrees < 10.f || degrees > 100.f) throw std::invalid_argument("Invalid camera FOV");\n    verticalFov_ = degrees;\n}\n\nglm::mat4 Camera::projection(float aspect, float verticalFovDegrees) {\n    if (!std::isfinite(verticalFovDegrees) || verticalFovDegrees < 10.f || verticalFovDegrees > 100.f) throw std::invalid_argument("Invalid camera FOV");\n    glm::mat4 matrix = glm::perspectiveRH_ZO(glm::radians(verticalFovDegrees), aspect, 0.25f, 120.0f);')],
'src/render/Renderer.cpp':[
('preRotation * Camera::projection(aspect) * camera.view()', 'preRotation * camera.projectionForView(aspect) * camera.view()'),
('makeFrameUniform(Camera::projection(aspect) * camera.view()', 'makeFrameUniform(camera.projectionForView(aspect) * camera.view()')],
'src/main.cpp':[
('#include "platform/mobile/player_asset.hpp"\n',''),
('    std::filesystem::path mannequin;\n',''),
('if (flag == "--explore" && i + 1 < argc) { options.explore=true; options.mannequin=argv[++i]; continue; }','if (flag == "--explore") { options.explore=true; continue; }'),
('    std::optional<DrawItem> mannequin;\n',''),
('        mannequin=registerMannequin(options.mannequin,registry,materials);\n        scene.reserve(scene.size()+1);\n',''),
('            auto pose=player.pose(obstacles);','            auto pose=player.pose();'),
('if (controls.toggle || controls.reset)', 'if (controls.zoomLog != 0.f || controls.reset)'),
('controls.reset ? "reset" : "toggle", player.view()==View::first ? "first" : "third"','controls.reset ? "reset" : "zoom", "first"'),
('            if (pose.bodyVisible) scene.push_back(placeMannequin(*mannequin,pose));','            camera.setVerticalFov(player.verticalFov());\n            if (controls.zoomLog != 0.f || controls.reset) __android_log_print(ANDROID_LOG_INFO,"PainterEngine","PAINTER_ZOOM factor=%.5f fov=%.5f",player.zoom(),player.verticalFov());'),
('hud.build(touch,player.view());','hud.build(touch,player.zoom());'),
('auto p=player.pose(obstacles);','auto p=player.pose();',2),
('player.view()==View::first ? "first" : "third"','"first"',2),
('            if (options.explore && !scene.empty() && scene.back().mesh == mannequin->mesh) scene.pop_back();\n',''),
('        if (options.explore && !scene.empty() && scene.back().mesh == mannequin->mesh) scene.pop_back();\n',''),
('PAINTER_POSE event=surface_loss view=%s feet=%.4f,%.4f,%.4f eye=%.4f,%.4f,%.4f yaw=%.4f", "first",p.feet.x,p.feet.y,p.feet.z,p.eye.x,p.eye.y,p.eye.z,p.yaw);','PAINTER_POSE event=surface_loss view=%s feet=%.4f,%.4f,%.4f eye=%.4f,%.4f,%.4f yaw=%.4f zoom=%.5f fov=%.5f", "first",p.feet.x,p.feet.y,p.feet.z,p.eye.x,p.eye.y,p.eye.z,p.yaw,player.zoom(),player.verticalFov());'),
('PAINTER_POSE event=first_frame view=%s feet=%.4f,%.4f,%.4f eye=%.4f,%.4f,%.4f yaw=%.4f", "first",p.feet.x,p.feet.y,p.feet.z,p.eye.x,p.eye.y,p.eye.z,p.yaw);','PAINTER_POSE event=first_frame view=%s feet=%.4f,%.4f,%.4f eye=%.4f,%.4f,%.4f yaw=%.4f zoom=%.5f fov=%.5f", "first",p.feet.x,p.feet.y,p.feet.z,p.eye.x,p.eye.y,p.eye.z,p.yaw,player.zoom(),player.verticalFov());')],
'android/app/src/main/java/org/painterengine/mobile/PainterActivity.java':[
('args.addAll(Arrays.asList("--explore",root.resolve("scenes/mannequin.glb").toString()))','args.add("--explore")')],
'android/app/src/main/java/org/painterengine/mobile/PainterAssets.java':[
('"scenes/mannequin.glb","scenes/arch.glb"','"scenes/arch.glb"'),
('        return root;','        // Remove only the retired asset inside this app-owned staging directory.\n        Files.deleteIfExists(root.resolve("scenes/mannequin.glb"));\n        return root;')],
'scripts/package-android.sh':[
(",('scenes/mannequin.glb','assets/demo/mobile/mannequin.glb')",''),
(",'assets/scenes/mannequin.glb'",''),
("print('Exploration APK assets present')","    if 'assets/scenes/mannequin.glb' in z.namelist(): raise SystemExit('Unexpected retired mannequin')\nprint('FPS exploration APK assets present; mannequin absent')")],
# Keep original jump test with only HUD API adjusted.
 'tests/mobile_jump.cpp':[('hud.build(touch,View::third);','hud.build(touch,1);')],
}
REPLACE={'src/platform/mobile/explore.hpp':'explore.hpp','src/platform/mobile/hud.hpp':'hud.hpp','tests/mobile_explore.cpp':'test_fps.cpp'}
# The replacement mobile_explore test explicitly retains collision and resource checks.
def transform(path, s):
    if path in REPLACE:return (HERE/REPLACE[path]).read_text()
    for old,new,*n in RULES[path]:
        count=n[0] if n else 1
        if s.count(old)!=count:raise ValueError(f'{path}: expected {count} anchor(s), found {s.count(old)}: {old[:100]!r}')
        s=s.replace(old,new)
    return s

def changes(root):
    result={}
    for path in list(REPLACE)+list(RULES):
        old=(root/path).read_text();new=transform(path,old)
        if old==new:raise ValueError(f'{path}: no change')
        result[path]=(old,new)
    return result

def main():
    p=argparse.ArgumentParser();p.add_argument('--root',type=Path,default=Path.cwd());p.add_argument('--apply',action='store_true');a=p.parse_args()
    root=a.root.resolve();head=subprocess.check_output(['git','-C',str(root),'rev-parse','HEAD'],text=True).strip()
    if head!=PIN:raise SystemExit(f'Expected {PIN}, found {head}. Review and adapt manually; no writes.')
    result=changes(root)
    for path,(old,new) in result.items():
        if subprocess.run(['git','-C',str(root),'diff','--quiet','HEAD','--',path]).returncode!=0:raise SystemExit(f'Changed tracked source {path}; no writes.')
        print(''.join(difflib.unified_diff(old.splitlines(True),new.splitlines(True),fromfile='a/'+path,tofile='b/'+path)),end='')
    if a.apply:
        for path,(_,new) in result.items():(root/path).write_text(new)
        print('Applied candidate; review git diff and update device verification scripts before build.')
if __name__=='__main__':main()
