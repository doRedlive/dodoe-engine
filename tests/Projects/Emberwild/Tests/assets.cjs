// Verify the native scene, prefab assets and slice references without an editor dependency.
const fs = require("node:fs"), path = require("node:path"), assert = require("node:assert/strict");
const root=path.resolve(__dirname,"..");
const read=p=>fs.readFileSync(path.join(root,p));
const json=p=>JSON.parse(read(p));
const project=json("Emberwild.doproj").Project;
const scenePath=project.AssetDirectory+"/Scenes/"+project.StartSceneName+".doscn";
const scene=json(scenePath), ids=new Set(), names=new Set(), slices=new Map(), prefabs=new Map();
function unique(id){
    assert(Number.isSafeInteger(id) && !ids.has(id),"Duplicate/invalid id "+id);
    ids.add(id);
}
function componentsOf(entity){
    return Object.fromEntries(entity.m_native_components.map(c=>[c.m_type_name,JSON.parse(c.m_component)]));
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

const scriptPaths=new Map();
for(const file of fs.readdirSync(path.join(root,"Assets/Scripts/Emberwild")).filter(p=>p.endsWith(".lua"))){
    const scriptPath="Scripts/Emberwild/"+file;
    const meta=json("Assets/"+scriptPath+".meta");
    unique(meta.guid);
    assert.equal(meta.importer,"LuaScriptImporter");
    scriptPaths.set(meta.guid,scriptPath);
}
function resolveScript(component){
    const scriptPath=scriptPaths.get(component.script.asset_id);
    assert(scriptPath,"Unknown Lua script asset "+component.script.asset_id);
    return scriptPath;
}

// Prefabs own reusable visuals and their behaviour scripts.
const expectedPrefabs={
    Player:{script:"Scripts/Emberwild/PlayerView.lua",slice:["7164028000000003/4","walker3"]},
    Campfire:{script:"Scripts/Emberwild/BuildingView.lua",slice:["7164028000000004/1","camp0"]},
    Tower:{script:"Scripts/Emberwild/BuildingView.lua",slice:["7164028000000004/2","camp1"]},
    Lamp:{script:"Scripts/Emberwild/BuildingView.lua",slice:["7164028000000004/3","camp2"]},
    Wolf:{script:"Scripts/Emberwild/WolfView.lua",slice:["7164028000000004/4","camp3"]},
    ToughWolf:{script:"Scripts/Emberwild/WolfView.lua",slice:["7164028000000004/5","camp4"]}
};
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
for(const [name,expected] of Object.entries(expectedPrefabs)){
    const prefabPath="Assets/Prefabs/"+name+".prefab";
    const prefab=json(prefabPath), meta=json(prefabPath+".meta");
    unique(meta.guid);
    assert.equal(meta.importer,"PrefabImporter");
    assert.equal(prefab.m_entities.length,1,name+" should stay a single-root prefab");
    const entity=prefab.m_entities[0];
    assert.equal(entity.m_name,name);
    const components=componentsOf(entity);
    assert.equal(components.IDComponent.id,entity.m_uuid);
    assert.equal(resolveScript(components.LuaScriptComponent),expected.script);
    assert(read("Assets/"+expected.script).length>0);
    const sprite=components.SpriteRendererComponent.sprite;
    const pair=sprite.asset_id+"/"+sprite.sub_object_id;
    assert.equal(slices.get(pair),expected.slice[1],name+" sprite slice");
    assert.equal(pair,expected.slice[0],name+" sprite reference");
    assert(components.TransformComponent.scale[0]>0&&components.TransformComponent.scale[0]<1,
        name+" preview scale");
    assert(components.TransformComponent.scale[1]>0&&components.TransformComponent.scale[1]<1,
        name+" preview scale");
    if(name==="Player"){
        assert(components.AnimatorComponent,"Player animator component");
        assert.equal(components.AnimatorComponent.controller.asset_id,7164028000003101);
        assert.equal(components.AnimatorComponent.controller.sub_object_id,0);
        assert.equal(components.AnimatorComponent.speed,1);
        assert.equal(components.AnimatorComponent.play_on_awake,true);
    }else{
        assert(!components.AnimatorComponent,name+" keeps static sprite without animator");
    }
    prefabs.set(meta.guid,name);
}

// Player frame animation lives in AnimatorController/Anim2DClip assets that reference atlas slices.
const expectedClips={
    WalkerIdleSide:{guid:7164028000003001,frames:[1]},
    WalkerIdleDown:{guid:7164028000003002,frames:[4]},
    WalkerIdleUp:{guid:7164028000003003,frames:[7]},
    WalkerWalkSide:{guid:7164028000003004,frames:[1,2,1,3]},
    WalkerWalkDown:{guid:7164028000003005,frames:[4,5,4,6]},
    WalkerWalkUp:{guid:7164028000003006,frames:[7,8,7,9]}
};
const clipIds=new Map();
for(const [name,expected] of Object.entries(expectedClips)){
    const clipPath="Assets/Animations/"+name+".doaniclip";
    const clip=json(clipPath), meta=json(clipPath+".meta");
    unique(meta.guid);
    assert.equal(meta.guid,expected.guid,name+" guid");
    assert.equal(meta.importer,"Anim2DClipImporter");
    assert.equal(clip.loop,true,name+" loop");
    assert.equal(clip.frame_ms,125,name+" frame_ms");
    assert.equal(clip.events.length,0,name+" events");
    assert.equal(clip.frames.length,expected.frames.length,name+" frame count");
    expected.frames.forEach((slice,index)=>{
        const frame=clip.frames[index];
        assert.equal(frame.duration,125,name+" frame duration");
        assert.equal(frame.texture.asset_id,7164028000000003,name+" uses walker atlas");
        assert.equal(frame.texture.sub_object_id,slice,name+" frame "+index+" slice");
        assert(slices.has(frame.texture.asset_id+"/"+frame.texture.sub_object_id),name+" frame slice");
    });
    clipIds.set(meta.guid,name);
}
const walkerPath="Assets/Animations/Walker.doanim";
const walker=json(walkerPath), walkerMeta=json(walkerPath+".meta");
unique(walkerMeta.guid);
assert.equal(walkerMeta.guid,7164028000003101);
assert.equal(walkerMeta.importer,"AnimatorControllerImporter");
assert.deepEqual(walker.parameters.map(p=>p.name),["Dir","Walking","Pace"]);
assert.equal(walker.parameters[0].type,1);
assert.equal(walker.parameters[0].default_int,3);
assert.equal(walker.parameters[1].type,2);
assert.equal(walker.parameters[2].type,0);
assert.equal(walker.parameters[2].default_float,1);
assert.deepEqual(walker.states.map(s=>s.name),["Idle","Walk"]);
assert.equal(walker.states[1].speed_parameter,"Pace");
for(const state of walker.states){
    assert.equal(state.use_blend_tree,true,state.name+" blend tree");
    assert.equal(state.blend_tree.mode,0,state.name+" 1D blend tree");
    assert.equal(state.blend_tree.parameter,"Dir");
    assert.deepEqual(state.blend_tree.children.map(c=>c.threshold),[0,3,6]);
    for(const child of state.blend_tree.children){
        assert.equal(child.clip.type,1,state.name+" 2D clip");
        assert(clipIds.has(child.clip.clip_2d.asset_id),state.name+" clip reference");
        assert.equal(child.clip.clip_2d.sub_object_id,0);
    }
}
assert.equal(walker.transitions.length,2);
assert.equal(walker.default_state,0);
assert.equal(walker.layers.length,1);
assert.equal(walker.layers[0].default_state,0);

// Terrain is authored as editor-visible prefab chunks placed in the scene.
const terrainChunks={
    TerrainChunk_0_0:7164028000002011,
    TerrainChunk_1_0:7164028000002012,
    TerrainChunk_0_1:7164028000002013,
    TerrainChunk_1_1:7164028000002014
};
for(const [name,expectedGuid] of Object.entries(terrainChunks)){
    const prefabPath="Assets/Prefabs/Terrain/"+name+".prefab";
    const prefab=json(prefabPath), meta=json(prefabPath+".meta");
    unique(meta.guid);
    assert.equal(meta.guid,expectedGuid,name+" guid");
    assert.equal(meta.importer,"PrefabImporter");
    assert(prefab.m_entities.length>10,name+" should contain map sprites");
    const root=prefab.m_entities[0];
    assert.equal(root.m_name,name);
    const rootComponents=componentsOf(root);
    assert.equal(rootComponents.IDComponent.id,root.m_uuid);
    assert.equal(rootComponents.TagComponent.tag,"TerrainChunk");
    assert.equal(rootComponents.HierarchyComponent.child_count,prefab.m_entities.length-1);
    const counts={TerrainGround:0,TerrainWater:0,TerrainGrove:0};
    const childNames=new Set();
    for(const child of prefab.m_entities.slice(1)){
        const components=componentsOf(child);
        assert.equal(components.IDComponent.id,child.m_uuid);
        assert.equal(components.IDComponent.name,child.m_name);
        assert(!childNames.has(child.m_name),"Duplicate chunk child "+child.m_name);
        childNames.add(child.m_name);
        assert.equal(components.HierarchyComponent.parent_uuid,root.m_uuid);
        assert.equal(components.HierarchyComponent.child_count,0);
        const sprite=components.SpriteRendererComponent.sprite;
        assert(slices.has(sprite.asset_id+"/"+sprite.sub_object_id),child.m_name+" sprite");
        assert(components.TransformComponent.scale[0]>0&&components.TransformComponent.scale[1]>0,
            child.m_name+" positive scale");
        assert(Number.isFinite(components.TransformComponent.position[0])&&
            Number.isFinite(components.TransformComponent.position[1]),child.m_name+" position");
        const tag=components.TagComponent.tag;
        assert(tag in counts,child.m_name+" tag "+tag);
        counts[tag]++;
        if(tag==="TerrainGrove")assert(/^grove_[0-8]_-?\d+_-?\d+$/.test(child.m_name),child.m_name);
    }
    assert.equal(counts.TerrainGround,1,name+" ground");
    assert(counts.TerrainGrove>0&&counts.TerrainWater>0,name+" terrain content");
    prefabs.set(meta.guid,name);
}

// The scene stays small: a few root objects, explicit groups and prefab instances.
assert(scene.m_entities.length<=32,"Scene contains too many objects: "+scene.m_entities.length);
let cameras=0,scripts=0,prefabInstances=0;
const parents=new Map();
for(const entity of scene.m_entities){
    unique(entity.m_uuid);
    assert(!names.has(entity.m_name));names.add(entity.m_name);
    assert(!entity.m_name.startsWith("EW_"),"Legacy pooled sprite found in scene: "+entity.m_name);
    const components=componentsOf(entity);
    assert.equal(components.IDComponent.id,entity.m_uuid);
    assert.equal(components.IDComponent.name,entity.m_name);
    if(components.CameraComponent){
        assert.equal(components.CameraComponent.type,2);
        assert.equal(components.TagComponent.tag,"PrimaryCamera");cameras++;
    }
    if(components.LuaScriptComponent){
        assert(read("Assets/"+resolveScript(components.LuaScriptComponent)).length>0);
        scripts++;
    }
    if(components.PrefabInstanceComponent){
        const ref=components.PrefabInstanceComponent.prefab;
        assert.equal(prefabs.get(ref.asset_id),entity.m_name,"Unknown prefab instance "+entity.m_name);
        prefabInstances++;
    }
    if(components.HierarchyComponent){
        parents.set(entity.m_uuid,components.HierarchyComponent.parent_uuid);
    }
}
assert.equal(cameras,1);assert.equal(scripts,3);assert.equal(prefabInstances,5);
for(const name of Object.keys(terrainChunks)){
    assert(names.has(name),"Missing terrain chunk instance "+name);
}
const world=scene.m_entities.find(e=>e.m_name==="World");
assert(world,"Missing World root");
const worldUuid=world.m_uuid;
for(const group of ["Actors","Buildings","Effects"]){
    const entity=scene.m_entities.find(e=>e.m_name===group);
    assert(entity,"Missing "+group+" group");
    assert.equal(parents.get(entity.m_uuid),worldUuid,group+" should be parented to World");
}
assert.equal(componentsOf(world).HierarchyComponent.child_count,3);
assert(!fs.existsSync(path.join(root,"Tools/scene.cjs")),"Legacy scene generator should stay removed");
console.log("OK",ids.size,"unique ids,",slices.size,"slices,",names.size,"scene entities,",prefabs.size,"prefabs");
