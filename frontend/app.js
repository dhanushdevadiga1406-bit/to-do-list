const API = 'http://localhost:8080/todos'
const listEl = document.getElementById('todos')
const form = document.getElementById('addForm')
const input = document.getElementById('newTodo')

async function load(){
  const r = await fetch(API)
  const data = await r.json()
  render(data)
}

function render(items){
  listEl.innerHTML = ''
  for(const it of items){
    const li = document.createElement('li')
    li.className = it.done? 'done':''
    const left = document.createElement('div'); left.className='left'
    const cb = document.createElement('input'); cb.type='checkbox'; cb.checked = it.done
    cb.addEventListener('change', ()=> toggle(it.id, cb.checked))
    const txt = document.createElement('div'); txt.className='text'; txt.textContent = it.text
    left.appendChild(cb); left.appendChild(txt)
    const actions = document.createElement('div'); actions.className='actions'
    const del = document.createElement('button'); del.textContent='Delete'; del.addEventListener('click', ()=> remove(it.id))
    actions.appendChild(del)
    li.appendChild(left); li.appendChild(actions)
    listEl.appendChild(li)
  }
}

async function add(text){
  await fetch(API, {method:'POST', headers:{'Content-Type':'application/json'}, body: JSON.stringify({text})})
  input.value=''
  load()
}

async function toggle(id, done){
  await fetch(`${API}/${id}`, {method:'PUT', headers:{'Content-Type':'application/json'}, body: JSON.stringify({done})})
  load()
}

async function remove(id){
  await fetch(`${API}/${id}`, {method:'DELETE'})
  load()
}

form.addEventListener('submit',(e)=>{e.preventDefault(); const v = input.value.trim(); if(!v) return; add(v)})
load().catch(e=>console.error(e))
