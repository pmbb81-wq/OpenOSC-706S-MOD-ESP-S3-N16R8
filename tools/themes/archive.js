(() => {
  const status = document.getElementById('pack-status');
  const input = document.getElementById('pack-file');
  const save = document.getElementById('pack-export');
  const grid = document.getElementById('imported-themes');
  const limit = 16 * 1024 * 1024;
  const encoder = new TextEncoder();
  const decoder = new TextDecoder('utf-8', {fatal:true});
  const baseCards = [...document.querySelectorAll('button[data-preview]')];
  let imported = [];
  let imageUrls = [];

  function database() {
    return new Promise((resolve,reject) => {
      const open = indexedDB.open('openosc-theme-packs',1);
      open.onupgradeneeded = () => open.result.createObjectStore('packs');
      open.onsuccess = () => resolve(open.result);
      open.onerror = () => reject(open.error);
    });
  }
  async function storage(items) {
    const db = await database();
    try {
      return await new Promise((resolve,reject) => {
        const tx = db.transaction('packs', items ? 'readwrite' : 'readonly');
        const store = tx.objectStore('packs');
        const request = items ? store.put(items,'current') : store.get('current');
        tx.oncomplete = () => resolve(request.result);
        tx.onabort = () => reject(tx.error);
        tx.onerror = () => reject(tx.error);
      });
    } finally {db.close();}
  }
  function unpack(bytes) {
    let expanded = 0, count = 0;
    const files = fflate.unzipSync(bytes, {filter: entry => {
      if (!/^(?:[^/\\.][^/\\]*\/)*(?:theme\.json|preview\.(?:png|jpe?g))$/i.test(entry.name)) return false;
      const max = /theme\.json$/i.test(entry.name) ? 10240 : 1024 * 1024;
      expanded += entry.originalSize;
      if (++count > 300 || entry.originalSize > max || expanded > limit)
        throw Error('Paczka przekracza limit rozmiaru lub liczby plików.');
      return true;
    }});
    const result = [];
    for (const [path, bytes] of Object.entries(files)) {
      if (!/theme\.json$/i.test(path)) continue;
      const dir = path.slice(0,path.lastIndexOf('/')+1);
      const text = decoder.decode(bytes).replace(/^\uFEFF/,'');
      const theme = JSON.parse(text);
      if (!theme || theme.schema !== 1) throw Error('Nieprawidłowy theme.json w ' + path);
      const png = files[dir+'preview.png'];
      const jpg = files[dir+'preview.jpg'] || files[dir+'preview.jpeg'];
      const preview = png || jpg;
      const name = dir.split('/').filter(Boolean).at(-1) || 'Motyw';
      result.push({name, text, preview, ext:png?'png':'jpg'});
    }
    if (!result.length || result.length > 100) throw Error('ZIP musi zawierać od 1 do 100 plików theme.json.');
    return result;
  }

  function render() {
    imageUrls.forEach(url=>URL.revokeObjectURL(url));
    imageUrls = [];
    grid.replaceChildren();
    for (const theme of imported) {
      const card = document.createElement('article');
      const title = document.createElement('h2');
      title.textContent = theme.name;
      card.append(title);
      const actions = document.createElement('div');
      actions.className='actions';
      actions.style.margin='12px';
      const apply = document.createElement('button');
      apply.textContent='Zastosuj';
      apply.onclick = async () => {
        apply.disabled=true;
        status.textContent='Zapisywanie motywu…';
        try {
          const response=await fetch('/themes/apply', {method:'POST', body:theme.text, redirect:'manual'});
          if (response.type!=='opaqueredirect' && !response.ok)
            throw Error(await response.text());
          status.textContent='Zastosowano: '+theme.name;
        } catch(error) {status.textContent=error.message;} finally {apply.disabled=false;}
      };
      actions.append(apply);
      if (theme.preview?.length) {
        const url=URL.createObjectURL(new Blob([theme.preview],{type:theme.ext==='png'?'image/png':'image/jpeg'}));
        imageUrls.push(url);
        const img=document.createElement('img');img.src=url;img.alt='';img.loading='lazy';
        card.prepend(img);
        const button=document.createElement('button');
        button.textContent='Podgląd';button.className='secondary';
        button.setAttribute('aria-haspopup','dialog');
        button.onclick=()=>openThemePreview(button,theme.name,url);
        actions.append(button);
      }
      card.append(actions);grid.append(card);
    }
    grid.hidden=!imported.length;
  }

  const ready = storage().then(items=>{imported=items || [];render();}).catch(error=>{
    status.textContent='Pamięć przeglądarki niedostępna: '+error.message;
  });
  input.onchange=async()=>{
    const file=input.files[0];if(!file)return;
    input.disabled=save.disabled=true;
    try {
      await ready;
      if(file.size>limit)throw Error('Maksymalny rozmiar ZIP to 16 MiB.');
      const items=unpack(new Uint8Array(await file.arrayBuffer()));
      await storage(items);
      imported=items;render();
      status.textContent='Zaimportowano '+items.length+' motywów.';
    } catch(error){status.textContent='Import nieudany. '+error.message;}
    finally {input.value='';input.disabled=save.disabled=false;}
  };
  save.onclick=async()=>{
    await ready;
    input.disabled=save.disabled=true;
    try {
      const files=Object.create(null);
      const builtinNames=new Set();
      for(const button of baseCards){
        const id=button.dataset.preview;
        const card=button.closest('article');
        const folder=id.padStart(2,'0')+'_'+card.querySelector('h2').textContent.replace(/[^\w-]+/g,'_');
        const [json,preview]=await Promise.all([fetch('/themes/json?id='+id),fetch('/themes/preview?id='+id)]);
        if(!json.ok||!preview.ok)throw Error('Nie udało się pobrać motywu '+id);
        const theme=new Uint8Array(await json.arrayBuffer());
        builtinNames.add(JSON.stringify(JSON.parse(decoder.decode(theme))));
        files[folder+'/theme.json']=theme;
        files[folder+'/preview.jpg']=new Uint8Array(await preview.arrayBuffer());
      }
      imported.forEach((theme,i)=>{
        if(builtinNames.has(JSON.stringify(JSON.parse(theme.text))))return;
        const folder='import_'+(i+1)+'_'+theme.name.replace(/[^\w-]+/g,'_').slice(0,80);
        files[folder+'/theme.json']=encoder.encode(theme.text);
        if(theme.preview)files[folder+'/preview.'+theme.ext]=theme.preview;
      });
      const url=URL.createObjectURL(new Blob([fflate.zipSync(files,{level:0})],{type:'application/zip'}));
      const link=document.createElement('a');link.href=url;link.download='OpenOSC-Theme-Pack.zip';link.click();
      setTimeout(()=>URL.revokeObjectURL(url),2000);
      status.textContent='Paczka ZIP jest gotowa.';
    } catch(error){status.textContent='Eksport nieudany. '+error.message;}
    finally {input.disabled=save.disabled=false;}
  };
})();
