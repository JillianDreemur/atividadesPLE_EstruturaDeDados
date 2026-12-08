'use strict';
// ============================================================================
//  Interface da Árvore de Produtos.
//  Toda a lógica da BST roda no programa C++; aqui só chamamos a API local
//  e desenhamos/animamos o resultado.
// ============================================================================

const DX = 64;      // distância horizontal entre posições inorder
const DY = 96;      // distância vertical entre níveis
const R = 24;       // raio do nó
const MARGEM = 40;
const NS = 'http://www.w3.org/2000/svg';

const $ = (s) => document.querySelector(s);
const svg = $('#arvore-svg');
const camadaArestas = $('#camada-arestas');
const camadaExtras = $('#camada-extras');
const camadaNos = $('#camada-nos');

let estado = { arvore: null, inorder: [], tamanho: 0, altura: 0 };
const nos = new Map();      // codigo -> { g, codigo, rotulo, titulo }
const linhas = new Map();   // "pai-filho" -> { l, p, f }
let pos = new Map();        // codigo -> { x, y } (posição atual na tela)
let viewBox = [-200, -80, 400, 300];
let ocupado = false;
let fator = 1;              // velocidade das animações

const esperar = (ms) => new Promise((r) => setTimeout(r, ms * fator));

// ----------------------------------------------------------------------------
//  Comunicação com o C++
// ----------------------------------------------------------------------------
async function api(rota, params = {}) {
  const qs = new URLSearchParams(params).toString();
  const resp = await fetch(`/api/${rota}${qs ? '?' + qs : ''}`, { cache: 'no-store' });
  if (!resp.ok && resp.status !== 400) throw new Error('HTTP ' + resp.status);
  const dados = await resp.json();
  definirConexao(true);
  return dados;
}

function definirConexao(ok) {
  const el = $('#conexao');
  el.className = 'conexao ' + (ok ? 'ok' : 'erro');
  el.textContent = ok ? 'Servidor C++ conectado' : 'Servidor C++ desconectado';
}

// ----------------------------------------------------------------------------
//  Utilitários de SVG
// ----------------------------------------------------------------------------
function criar(tag, attrs = {}) {
  const e = document.createElementNS(NS, tag);
  for (const [k, v] of Object.entries(attrs)) e.setAttribute(k, v);
  return e;
}

function abreviar(txt, n) {
  return txt.length > n ? txt.slice(0, n - 1) + '…' : txt;
}

function criarNo(codigo, nome) {
  const g = criar('g', { class: 'no' });
  g.dataset.codigo = codigo;
  const titulo = criar('title');
  const anel = criar('circle', { r: R + 6, class: 'anel' });
  const bola = criar('circle', { r: R, class: 'bola' });
  const texto = criar('text', { class: 'codigo', 'text-anchor': 'middle', 'dominant-baseline': 'central' });
  texto.textContent = codigo;
  if (String(codigo).length > 4) texto.classList.add('longo');
  const rotulo = criar('text', { class: 'rotulo', 'text-anchor': 'middle', y: R + 17 });
  g.append(titulo, anel, bola, texto, rotulo);
  g.addEventListener('click', () => selecionarCodigo(codigo));
  camadaNos.appendChild(g);
  const item = { g, rotulo, titulo };
  atualizarNome(item, codigo, nome);
  return item;
}

function atualizarNome(item, codigo, nome) {
  item.rotulo.textContent = abreviar(nome, 13);
  item.titulo.textContent = `Código ${codigo} — ${nome}\n(clique para selecionar)`;
}

// Layout: x = posição no percurso inorder, y = profundidade.
// Numa BST isso coloca os códigos em ordem crescente da esquerda para a direita.
function calcularLayout(raiz) {
  const alvo = new Map();
  const ligacoes = [];
  let i = 0;
  let prof = 0;
  (function visitar(no, nivel, pai) {
    if (!no) return;
    visitar(no.esq, nivel + 1, no.codigo);
    alvo.set(no.codigo, { x: i++ * DX, y: nivel * DY, nome: no.nome });
    prof = Math.max(prof, nivel);
    if (pai !== null) ligacoes.push([pai, no.codigo]);
    visitar(no.dir, nivel + 1, no.codigo);
  })(raiz, 0, null);
  return { alvo, ligacoes, n: i, prof };
}

function calcularViewBox(n, prof) {
  if (n === 0) return viewBox.slice();
  let x = -R - MARGEM;
  let y = -R - MARGEM;
  let w = (n - 1) * DX + 2 * (R + MARGEM);
  let h = prof * DY + 2 * (R + MARGEM) + 16;
  const minW = 6 * DX, minH = 3.2 * DY;
  if (w < minW) { x -= (minW - w) / 2; w = minW; }
  if (h < minH) { h = minH; }
  return [x, y, w, h];
}

function animar(duracao, passo) {
  const total = duracao * fator;
  return new Promise((resolve) => {
    // aba em segundo plano: o navegador pausa requestAnimationFrame, então pula a animação
    if (document.hidden || total <= 0) { passo(1); resolve(); return; }
    const t0 = performance.now();
    let feito = false;
    const terminar = () => { if (!feito) { feito = true; passo(1); resolve(); } };
    setTimeout(terminar, total + 400);   // garantia caso os quadros parem
    function quadro(t) {
      if (feito) return;
      const k = Math.min(1, (t - t0) / total);
      if (k >= 1) { terminar(); return; }
      passo(k < 0.5 ? 4 * k * k * k : 1 - Math.pow(-2 * k + 2, 3) / 2);
      requestAnimationFrame(quadro);
    }
    requestAnimationFrame(quadro);
  });
}

function posicionarLinha(l, a, b) {
  l.setAttribute('x1', a.x); l.setAttribute('y1', a.y);
  l.setAttribute('x2', b.x); l.setAttribute('y2', b.y);
}

// Desenha a nova árvore animando a transição a partir da atual
function desenhar(raiz) {
  const { alvo, ligacoes, n, prof } = calcularLayout(raiz);
  const vbAlvo = calcularViewBox(n, prof);
  const vbInicio = viewBox.slice();
  const paiDe = new Map(ligacoes.map(([p, f]) => [f, p]));

  const inicio = new Map();
  const novos = new Set();
  for (const [c, a] of alvo) {
    if (!nos.has(c)) {
      nos.set(c, criarNo(c, a.nome));
      novos.add(c);
      const p = paiDe.get(c);
      const base = (p !== undefined && pos.get(p)) || a;
      inicio.set(c, { x: base.x, y: base.y });
    } else {
      atualizarNome(nos.get(c), c, a.nome);
      inicio.set(c, pos.get(c) || a);
    }
  }
  const saindo = [...nos.keys()].filter((c) => !alvo.has(c));

  const chaves = new Set();
  for (const [p, f] of ligacoes) {
    const k = p + '-' + f;
    chaves.add(k);
    if (!linhas.has(k)) {
      const l = criar('line', { class: 'aresta' });
      l.style.opacity = 0;
      camadaArestas.appendChild(l);
      linhas.set(k, { l, p, f, nova: true });
    } else {
      linhas.get(k).nova = false;
    }
  }

  return animar(600, (e) => {
    const agora = new Map();
    for (const [c, a] of alvo) {
      const i = inicio.get(c);
      const x = i.x + (a.x - i.x) * e;
      const y = i.y + (a.y - i.y) * e;
      agora.set(c, { x, y });
      const s = novos.has(c) ? Math.max(0.01, e) : 1;
      nos.get(c).g.setAttribute('transform', `translate(${x} ${y}) scale(${s})`);
    }
    for (const c of saindo) {
      const p = pos.get(c) || { x: 0, y: 0 };
      const g = nos.get(c).g;
      g.style.opacity = 1 - e;
      g.setAttribute('transform', `translate(${p.x} ${p.y}) scale(${1 - 0.5 * e})`);
    }
    for (const [k, obj] of linhas) {
      if (chaves.has(k)) {
        posicionarLinha(obj.l, agora.get(obj.p), agora.get(obj.f));
        if (obj.nova) obj.l.style.opacity = e;
      } else {
        obj.l.style.opacity = 1 - e;
      }
    }
    const vb = vbInicio.map((v, i) => v + (vbAlvo[i] - v) * e);
    svg.setAttribute('viewBox', vb.join(' '));
  }).then(() => {
    for (const c of saindo) { nos.get(c).g.remove(); nos.delete(c); }
    for (const [k, obj] of [...linhas]) if (!chaves.has(k)) { obj.l.remove(); linhas.delete(k); }
    pos = new Map([...alvo].map(([c, a]) => [c, { x: a.x, y: a.y }]));
    viewBox = vbAlvo;
  });
}

// ----------------------------------------------------------------------------
//  Destaques visuais
// ----------------------------------------------------------------------------
const CLASSES = ['visitado', 'encontrado', 'novo', 'removido', 'erro', 'sucessor', 'inorder'];

function marcar(codigo, classe) {
  const item = nos.get(codigo);
  if (!item) return;
  item.g.classList.remove(...CLASSES);
  item.g.classList.add(classe);
}

function marcarAresta(p, f) {
  const obj = linhas.get(p + '-' + f);
  if (obj) obj.l.classList.add('ativa');
}

function limparMarcas() {
  for (const { g } of nos.values()) g.classList.remove(...CLASSES);
  for (const { l } of linhas.values()) l.classList.remove('ativa');
  camadaExtras.replaceChildren();
  esconderFaixa();
  $('#vazia').classList.remove('alerta');
}

async function percorrerCaminho(caminho) {
  for (let i = 0; i < caminho.length; i++) {
    if (i > 0) marcarAresta(caminho[i - 1], caminho[i]);
    marcar(caminho[i], 'visitado');
    await esperar(430);
  }
}

// Círculo tracejado mostrando o ponteiro nulo onde a busca terminou
function mostrarNulo(pai, lado) {
  const p = pos.get(pai);
  if (!p) return;
  const x = p.x + (lado === 'esq' ? -DX * 0.55 : DX * 0.55);
  const y = p.y + DY * 0.72;
  const g = criar('g', { class: 'fantasma-no' });
  g.append(
    criar('line', { x1: p.x, y1: p.y, x2: x, y2: y }),
    criar('circle', { cx: x, cy: y, r: 17 }),
  );
  const t = criar('text', { x, y, 'text-anchor': 'middle', 'dominant-baseline': 'central' });
  t.textContent = 'null';
  g.appendChild(t);
  camadaExtras.appendChild(g);
}

function mostrarFaixa(texto, cor = '') {
  const f = $('#faixa');
  f.textContent = texto;
  f.className = 'faixa ' + cor;
  f.hidden = false;
}

function esconderFaixa() { $('#faixa').hidden = true; }

// ----------------------------------------------------------------------------
//  Painéis: estatísticas, inorder, histórico, avisos
// ----------------------------------------------------------------------------
function aplicarEstado(novo) {
  estado = novo;
  $('#st-tamanho').textContent = novo.tamanho;
  $('#st-altura').textContent = novo.altura;
  $('#st-menor').textContent = novo.inorder.length ? novo.inorder[0].codigo : '–';
  $('#st-maior').textContent = novo.inorder.length ? novo.inorder[novo.inorder.length - 1].codigo : '–';
  $('#vazia').hidden = novo.tamanho !== 0;
  desenharInorder(novo.inorder);
}

function criarChip(p) {
  const chip = document.createElement('button');
  chip.className = 'chip';
  chip.type = 'button';
  chip.title = `${p.codigo} — ${p.nome}`;
  chip.innerHTML = '<b></b><small></small>';
  chip.querySelector('b').textContent = p.codigo;
  chip.querySelector('small').textContent = p.nome;
  chip.addEventListener('click', () => selecionarCodigo(p.codigo));
  return chip;
}

function adicionarChip(caixa, p) {
  if (caixa.children.length) {
    const s = document.createElement('span');
    s.className = 'seta';
    s.textContent = '→';
    caixa.appendChild(s);
  }
  caixa.appendChild(criarChip(p));
}

function desenharInorder(lista) {
  const caixa = $('#inorder');
  caixa.replaceChildren();
  if (!lista.length) {
    caixa.innerHTML = '<span class="nada">Árvore vazia — o percurso não visita nenhum nó.</span>';
    return;
  }
  for (const p of lista) adicionarChip(caixa, p);
}

function registrar(tipo, titulo, detalhe = '') {
  const lista = $('#historico');
  lista.querySelector('.vazio-log')?.remove();
  const li = document.createElement('li');
  li.className = tipo;
  const hora = new Date().toLocaleTimeString('pt-BR', { hour: '2-digit', minute: '2-digit', second: '2-digit' });
  li.innerHTML = '<div class="h-topo"><strong></strong><time></time></div><p></p>';
  li.querySelector('strong').textContent = titulo;
  li.querySelector('time').textContent = hora;
  li.querySelector('p').textContent = detalhe;
  if (!detalhe) li.querySelector('p').remove();
  lista.prepend(li);
  while (lista.children.length > 60) lista.lastChild.remove();
}

function historicoVazio() {
  $('#historico').innerHTML = '<li class="vazio-log">As operações realizadas aparecem aqui.</li>';
}

function avisar(msg, tipo = 'info') {
  const a = document.createElement('div');
  a.className = 'aviso ' + tipo;
  a.textContent = msg;
  $('#avisos').appendChild(a);
  setTimeout(() => {
    a.classList.add('saindo');
    a.addEventListener('animationend', () => a.remove());
  }, 4200);
}

function selecionarCodigo(codigo) {
  const campo = $('#acao-codigo');
  campo.value = codigo;
  campo.classList.remove('piscar');
  void campo.offsetWidth;
  campo.classList.add('piscar');
}

// ----------------------------------------------------------------------------
//  Execução das operações (uma por vez)
// ----------------------------------------------------------------------------
async function executar(fn) {
  if (ocupado) return;
  ocupado = true;
  document.body.classList.add('ocupado');
  try {
    limparMarcas();
    await fn();
  } catch (e) {
    console.error(e);
    definirConexao(false);
    avisar('Não consegui falar com o programa C++. Ele está aberto? Rode o executar.bat.', 'erro');
  } finally {
    ocupado = false;
    document.body.classList.remove('ocupado');
  }
}

function lerCodigo(campo) {
  const v = campo.value.trim();
  if (!/^\d{1,6}$/.test(v) || Number(v) < 1) {
    campo.classList.remove('invalido');
    void campo.offsetWidth;
    campo.classList.add('invalido');
    campo.focus();
    avisar('Digite um código inteiro positivo de até 6 dígitos.', 'alerta');
    return null;
  }
  campo.classList.remove('invalido');
  return Number(v);
}

function tratarVazia(r, operacao) {
  const v = $('#vazia');
  v.classList.remove('alerta');
  void v.offsetWidth;
  v.classList.add('alerta');
  mostrarFaixa(`${operacao} em árvore vazia: raiz == nullptr`, 'ambar');
  avisar(r.mensagem, 'alerta');
  registrar('aviso', `${operacao}${r.codigo ? ' ' + r.codigo : ''} — árvore vazia`, r.mensagem);
}

async function inserir(codigo, nome) {
  const r = await api('inserir', { codigo, nome });
  if (r.motivo === 'invalido') { avisar(r.mensagem, 'alerta'); return; }

  await percorrerCaminho(r.caminho);

  if (!r.ok) {
    marcar(codigo, 'erro');
    mostrarFaixa(`Código ${codigo} duplicado`, 'vermelho');
    avisar(r.mensagem, 'erro');
    registrar('erro', `Inserção recusada: ${codigo}`, r.mensagem);
    return;
  }
  limparMarcas();
  await desenhar(r.estado.arvore);
  aplicarEstado(r.estado);
  marcar(codigo, 'novo');
  avisar(r.mensagem, 'sucesso');
  registrar('azul', `Inserido: ${codigo} – ${r.produto.nome}`, r.mensagem);
}

async function buscar(codigo) {
  const r = await api('buscar', { codigo });
  if (r.motivo === 'invalido') { avisar(r.mensagem, 'alerta'); return; }
  if (r.motivo === 'vazia') { tratarVazia(r, 'Busca'); return; }

  await percorrerCaminho(r.caminho);

  if (r.ok) {
    marcar(codigo, 'encontrado');
    mostrarFaixa(`Encontrado: ${codigo} – ${r.produto.nome}`, 'verde');
    avisar(r.mensagem, 'sucesso');
    registrar('sucesso', `Busca: ${codigo} encontrado`, r.mensagem);
  } else {
    const ultimo = r.caminho[r.caminho.length - 1];
    mostrarNulo(ultimo, r.lado);
    mostrarFaixa(`Código ${codigo} não existe na árvore`, 'vermelho');
    avisar(r.mensagem, 'erro');
    registrar('erro', `Busca: ${codigo} não encontrado`, r.mensagem);
  }
}

async function remover(codigo) {
  const r = await api('remover', { codigo });
  if (r.motivo === 'invalido') { avisar(r.mensagem, 'alerta'); return; }
  if (r.motivo === 'vazia') { tratarVazia(r, 'Remoção'); return; }

  await percorrerCaminho(r.caminho);

  if (!r.ok) {
    const ultimo = r.caminho[r.caminho.length - 1];
    mostrarNulo(ultimo, r.lado);
    mostrarFaixa(`Código ${codigo} não existe — nada removido`, 'vermelho');
    avisar(r.mensagem, 'erro');
    registrar('erro', `Remoção: ${codigo} não encontrado`, r.mensagem);
    return;
  }

  marcar(codigo, 'removido');
  if (r.caso === 1) {
    mostrarFaixa('Caso 1 · nó folha → basta desligar do pai', 'vermelho');
  } else if (r.caso === 2) {
    mostrarFaixa(`Caso 2 · um filho → ${r.filho} sobe para o lugar de ${codigo}`, 'violeta');
    await esperar(500);
    marcar(r.filho, 'sucessor');
  } else {
    mostrarFaixa(`Caso 3 · dois filhos → sucessor in-order ${r.sucessor} ocupa o lugar`, 'violeta');
    // mostra o caminho até o sucessor: um passo à direita, depois tudo à esquerda
    const sub = caminhoSucessor(codigo);
    for (const c of sub) {
      if (c !== r.sucessor) { marcar(c, 'visitado'); await esperar(330); }
    }
    marcar(r.sucessor, 'sucessor');
  }
  await esperar(1300);

  for (const { g } of nos.values()) g.classList.remove(...CLASSES);
  for (const { l } of linhas.values()) l.classList.remove('ativa');
  await desenhar(r.estado.arvore);
  aplicarEstado(r.estado);
  if (r.caso === 2) marcar(r.filho, 'sucessor');
  if (r.caso === 3) marcar(r.sucessor, 'sucessor');

  avisar(r.mensagem, 'sucesso');
  registrar(r.caso === 1 ? 'erro' : 'violeta', `Removido: ${codigo} (caso ${r.caso})`, r.mensagem);
}

// Caminho do nó até o sucessor in-order na árvore ATUAL (antes da remoção)
function caminhoSucessor(codigo) {
  const no = acharNo(estado.arvore, codigo);
  const caminho = [];
  let atual = no && no.dir;
  while (atual) { caminho.push(atual.codigo); atual = atual.esq; }
  return caminho;
}

function acharNo(no, codigo) {
  while (no && no.codigo !== codigo) no = codigo < no.codigo ? no.esq : no.dir;
  return no;
}

async function limpar() {
  const r = await api('limpar');
  await desenhar(r.estado.arvore);
  aplicarEstado(r.estado);
  avisar(r.mensagem, 'info');
  registrar('aviso', 'Árvore esvaziada', r.mensagem);
}

async function carregarExemplo() {
  const r = await api('exemplo');
  if (estado.tamanho) {
    await desenhar(null);
  }
  await desenhar(r.estado.arvore);
  aplicarEstado(r.estado);
  avisar(r.mensagem, 'sucesso');
  registrar('', 'Exemplo carregado', 'Produtos: ' + r.estado.inorder.map((p) => p.codigo).join(', '));
}

async function animarInorder() {
  if (!estado.tamanho) {
    tratarVazia({ codigo: '', mensagem: 'A árvore está vazia: o percurso inorder não visita nenhum nó.' }, 'Inorder');
    return;
  }
  mostrarFaixa('Inorder: esquerda → raiz → direita', '');
  const caixa = $('#inorder');
  caixa.replaceChildren();
  for (const p of estado.inorder) {
    marcar(p.codigo, 'inorder');
    adicionarChip(caixa, p);
    await esperar(480);
  }
  const ordem = estado.inorder.map((p) => p.codigo).join(' → ');
  mostrarFaixa('Inorder concluído: códigos em ordem crescente', 'verde');
  registrar('sucesso', 'Percurso Inorder', ordem);
}

// ----------------------------------------------------------------------------
//  Roteiro de apresentação
// ----------------------------------------------------------------------------
function todosNos(no, lista = []) {
  if (!no) return lista;
  todosNos(no.esq, lista);
  lista.push(no);
  todosNos(no.dir, lista);
  return lista;
}

function escolher(filtro, descricao) {
  const lista = todosNos(estado.arvore).filter(filtro);
  if (!lista.length) {
    avisar(estado.tamanho
      ? `Não há ${descricao} na árvore atual. Carregue o exemplo (passo 1).`
      : 'A árvore está vazia. Carregue o exemplo (passo 1).', 'alerta');
    return null;
  }
  // prefere um nó que não seja a raiz (fica mais didático)
  const semRaiz = lista.filter((n) => n !== estado.arvore);
  return (semRaiz.length ? semRaiz : lista)[0].codigo;
}

function codigoInexistente() {
  const cods = estado.inorder.map((p) => p.codigo);
  if (!cods.length) return 42;
  const meio = Math.floor(cods.length / 2);
  for (let d = 0; d < cods.length; d++) {
    for (const i of [meio + d, meio - d - 1]) {
      if (i >= 0 && i + 1 < cods.length && cods[i + 1] - cods[i] > 1) {
        return Math.floor((cods[i] + cods[i + 1]) / 2);
      }
    }
  }
  return cods[cods.length - 1] + 1;
}

const demos = {
  exemplo: () => carregarExemplo(),
  folha: async () => {
    const c = escolher((n) => !n.esq && !n.dir, 'nó folha');
    if (c !== null) { selecionarCodigo(c); await remover(c); }
  },
  umfilho: async () => {
    const c = escolher((n) => !!n.esq !== !!n.dir, 'nó com exatamente um filho');
    if (c !== null) { selecionarCodigo(c); await remover(c); }
  },
  doisfilhos: async () => {
    const c = escolher((n) => n.esq && n.dir, 'nó com dois filhos');
    if (c !== null) { selecionarCodigo(c); await remover(c); }
  },
  inexistente: async () => {
    const c = codigoInexistente();
    selecionarCodigo(c);
    await buscar(c);
  },
  vazia: async () => {
    if (estado.tamanho) await limpar();
    await esperar(400);
    await buscar(10);
    await esperar(1600);
    limparMarcas();
    await remover(10);
  },
  inorder: () => animarInorder(),
};

// ----------------------------------------------------------------------------
//  Eventos
// ----------------------------------------------------------------------------
$('#form-inserir').addEventListener('submit', (ev) => {
  ev.preventDefault();
  const campo = $('#ins-codigo');
  const codigo = lerCodigo(campo);
  if (codigo === null) return;
  const nome = $('#ins-nome').value.trim();
  executar(async () => {
    await inserir(codigo, nome);
    campo.value = '';
    $('#ins-nome').value = '';
    campo.focus();
  });
});

$('#form-acao').addEventListener('submit', (ev) => {
  ev.preventDefault();
  const codigo = lerCodigo($('#acao-codigo'));
  if (codigo !== null) executar(() => buscar(codigo));
});

$('#btn-remover').addEventListener('click', () => {
  const codigo = lerCodigo($('#acao-codigo'));
  if (codigo !== null) executar(() => remover(codigo));
});

$('#btn-limpar').addEventListener('click', () => {
  if (estado.tamanho && !confirm('Remover todos os produtos da árvore?')) return;
  executar(limpar);
});

$('#btn-limpar-log').addEventListener('click', historicoVazio);

document.querySelectorAll('[data-demo]').forEach((b) => {
  b.addEventListener('click', () => executar(demos[b.dataset.demo]));
});

$('#velocidade').addEventListener('change', (ev) => {
  fator = Number(ev.target.value);
  try { localStorage.setItem('velocidade', ev.target.value); } catch (_) { /* sem armazenamento */ }
});

// ----------------------------------------------------------------------------
//  Início
// ----------------------------------------------------------------------------
(function iniciar() {
  try {
    const v = localStorage.getItem('velocidade');
    if (v) { $('#velocidade').value = v; fator = Number(v) || 1; }
  } catch (_) { /* sem armazenamento */ }
  historicoVazio();
  svg.setAttribute('viewBox', viewBox.join(' '));
  executar(async () => {
    const r = await api('estado');
    await desenhar(r.estado.arvore);
    aplicarEstado(r.estado);
  });
})();
