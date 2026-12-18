'use strict';
const token = document.querySelector('meta[name=review-token]').content;
const live = location.protocol === 'http:' && token !== 'LOCAL_REVIEW_TOKEN';
const controls = new Map();
const notice = document.querySelector('#connection');
const headers = {'X-Review':token,'Content-Type':'application/json'};
function element(tag, text) {
  const e=document.createElement(tag);
  if(text) e.textContent=text;
  return e;
}
async function refresh() {
  if (!live) return;
  try {
    const res=await fetch('/feedback',{headers});
    if (!res.ok) throw Error();
    const rows=await res.json();
    notice.textContent='Local review connected';
    for (const [key,c] of controls) {
      const items=rows.filter(r=>r.feature===key);
      if (JSON.stringify(items)===c.last) continue;
      c.last=JSON.stringify(items);
      c.list.replaceChildren();
      c.title.textContent=items.length ? 'Feedback · '+items.length : 'Comment on this feature';
      for(const item of items) {
        const block=element('div');
        block.className='reply';
        block.append(element('small',new Date(item.at).toLocaleString()+'  /  '+(item.build||'Draft')+'  /  '+item.status),
          element('p',item.comment),element('p',item.reply || 'Waiting for the read-only Codex review…'));
        if(item.status==='Saved') {
          const retry=element('button','Retry review');
          retry.onclick=()=>submit({retry:item.id},c,retry);
          block.append(retry);
        }
        c.list.append(block);
      }
    }
  } catch {notice.textContent='Disconnected · reopen the report launcher and refresh';}
}
async function submit(data,c,button) {
  button.disabled=true;
  c.msg.textContent='Saving…';
  try {
    const res=await fetch('/feedback',{method:'POST',headers,body:JSON.stringify(data)});
    if(!res.ok) throw Error(res.status===429?'Queue busy. Try again shortly.':'Submission failed. Refresh and check the connection.');
    if(data.comment) {c.field.value='';sessionStorage.removeItem(c.key);}
    c.msg.textContent='Saved locally · review requested';
    await refresh();
  } catch(e) { c.msg.textContent=e.message+' Check the history before resubmitting.'; }
  finally {button.disabled=false;}
}
for(const card of document.querySelectorAll('article[id]')) {
  const box=element('details'),title=element('summary','Comment on this feature');
  const list=element('div'),msg=element('small');
  msg.setAttribute('role','status');
  box.append(title,list);
  if(live) {
    const field=element('textarea'),send=element('button','Submit for review');
    const key=location.pathname+'_'+card.id;
    field.rows=3;field.maxLength=2400;
    field.placeholder='What should change or stay the same?';
    field.setAttribute('aria-label','Comment on '+card.querySelector('h2').textContent);
    field.value=sessionStorage.getItem(key)||'';
    field.oninput=()=>sessionStorage.setItem(key,field.value);
    const c={title,list,msg,field,key};
    controls.set(card.id,c);
    send.onclick=()=>{if(field.value.trim())submit({feature:card.id,comment:field.value.trim()},c,send);else field.focus();};
    box.append(field,send,msg);
    if(field.value) box.open=true;
  } else box.append(element('p','Open the report using Open Report.cmd to enable feedback.'));
  card.append(box);
}
if(live){refresh();setInterval(refresh,3500);}
else notice.textContent='Preview only · use Open Report.cmd for comments';
