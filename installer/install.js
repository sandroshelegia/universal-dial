const byId = id => document.getElementById(id);
const box = byId("confirm");
const status = byId("status");
const mount = byId("mount");
const sizes = {elecrow:480, waveshare:360, m5stack:240};
let model, ticket=0;
const project=document.querySelector('meta[name="project"]')?.content;
if (project) {
  byId("repo").href="https://github.com/"+project;
  byId("repo").textContent="github.com/"+project;
  byId("hacs").hidden=false;
}
function link(path,label) {
  const a=document.createElement("a");
  a.href=path; a.textContent=label; a.download="";
  return a;
}
async function refresh(){
  const generation=++ticket;
  mount.replaceChildren();
  if(!box.checked){status.textContent="Confirm the board and backup to enable USB installation.";return;}
  if(!isSecureContext || !("serial" in navigator)){
    status.textContent="Open the installer over HTTPS or localhost in desktop Chrome or Edge for USB access.";return;
  }
  status.textContent="Checking the firmware…";
  try{
    const manifest=model+"/manifest.json";
    const response=await fetch(manifest,{cache:"no-store"});
    if(!response.ok)throw Error();
    const data=await response.json();
    if(data.builds[0].chipFamily!=="ESP32-S3" || data.builds[0].parts[0].offset!==0)throw Error();
    await import("./web/install-button.js");
    if(generation!==ticket)return;
    const widget=document.createElement("esp-web-install-button");
    widget.setAttribute("manifest",manifest);
    const button=document.createElement("button");
    button.slot="activate";button.textContent="Connect "+modelLabel();
    widget.append(button);mount.append(widget);
    status.textContent="Choose the dial’s USB port, then select Install. Use erase for a fresh setup.";
  }catch{
    if(generation===ticket)status.textContent="Installer files unavailable. Reload this page from the published site or a local web server.";
  }
}
function modelLabel(){return {elecrow:"Elecrow",waveshare:"Waveshare",m5stack:"M5Stack"}[model];}
document.querySelector("fieldset").onchange=e=>{
  model=e.target.value;box.checked=false;box.disabled=false;
  byId("preview").src="screens-"+sizes[model]+".png";
  byId("manual").replaceChildren(link(model+"/firmware.factory.bin",modelLabel()+" factory image")," · ",link(model+"/SHA256SUMS","SHA-256")," · ",link(model+"/components.zip","Components and licenses")," · ",link(model+"/sources.zip","Generated and managed sources"));
  refresh();
};
box.onchange=refresh;
