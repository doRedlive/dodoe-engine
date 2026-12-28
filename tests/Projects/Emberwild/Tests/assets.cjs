// Verify the native scene and slice references without an editor dependency.
const fs = require("node:fs"), path = require("node:path"), assert = require("node:assert/strict");
const root=path.resolve(__dirname,"..");
const read=p=>fs.readFileSync(path.join(root,p));
const json=p=>JSON.parse(read(p));
const project=json("Emberwild.doproj").Project;
const scenePath=project.AssetDirectory+"/Scenes/"+project.StartSceneName+".doscn";
const scene=json(scenePath), ids=new Set(), names=new Set(), slices=new Map();
function unique(id){
    assert(Number.isSafeInteger(id) && !ids.has(id),"Duplicate/invalid id "+id);
    ids.add(id);
}
assert.equal(project.Name,"Emberwild");
assert.equal(scene.m_name,project.StartSceneName);
unique(json(scenePath+".meta").guid);
const hudPath="Assets/UI/GameHUD.doui", hud=json(hudPath);
unique(json(hudPath+".meta").guid);
const controller=read("Assets/Scripts/"+hud.controller.replaceAll(".","/")+".lua").toString();
const controls=new Set(), actions=new Set();
function visit(node) {
    assert(node.id && !controls.has(node.id), "Duplicate or missing control ID");
    controls.add(node.id);
    if(node.type==="Button"){
        assert(node.events.onClick.length>0,node.id);
        actions.add(node.id);
    }
    for(const handlers of Object.values(node.events||{})){
        for(const {method} of handlers)assert(controller.includes(":"+method+"("),method);
    }
    for(const child of node.children||[])visit(child);
}
visit(hud.root);
assert.deepEqual(actions,new Set(["Map","Help","Pause","Fire","Tower","Lamp","Bait","Strong","Auto","Upgrade","Remove","Cancel"]));
console.log("OK",controls.size,"HUD controls,",actions.size,"button bindings");
for(const file of fs.readdirSync(path.join(root,"Assets/Textures")).filter(p=>p.endsWith(".png"))){
    const filename="Assets/Textures/"+file, image=read(filename), meta=json(filename+".meta");
    assert.equal(image.readUInt32BE(0),0x89504e47,file+" requires the PNG, not an LFS pointer");
    unique(meta.guid);
    for(const sp of meta.sprites){
        const [x,y,right,top]=sp.slice;
        assert(x>=0&&y>=0&&x<right&&y<top&&right<=image.readUInt32BE(16)&&top<=image.readUInt32BE(20));
        const pair=meta.guid+"/"+sp.local_id;
        assert(!slices.has(pair));slices.set(pair,sp.name);
    }
}
let cameras=0,scripts=0;
const used=new Set();
for(const entity of scene.m_entities){
    unique(entity.m_uuid);
    assert(!names.has(entity.m_name));names.add(entity.m_name);
    const components=Object.fromEntries(entity.m_native_components.map(c=>[c.m_type_name,JSON.parse(c.m_component)]));
    assert.equal(components.IDComponent.id,entity.m_uuid);
    assert.equal(components.IDComponent.name,entity.m_name);
    if(components.CameraComponent){
        assert.equal(components.CameraComponent.type,2);
        assert.equal(components.TagComponent.tag,"PrimaryCamera");cameras++;
    }
    if(components.LuaScriptComponent){
        assert(read("Assets/"+components.LuaScriptComponent.script_path).length>0);
        scripts++;
    }
    if(components.SpriteRendererComponent){
        const sprite=components.SpriteRendererComponent.sprite;
        const name=slices.get(sprite.asset_id+"/"+sprite.sub_object_id);
        assert(name&&entity.m_name.startsWith("EW_"+name+"_"));used.add(name);
    }
}
assert.equal(cameras,1);assert.equal(scripts,1);assert.equal(used.size,slices.size);
console.log("OK",ids.size,"unique ids,",slices.size,"slices,",names.size,"entities");
