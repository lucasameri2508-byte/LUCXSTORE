const root = "../catalog/";
let cats = [], items = [], active = "games", query = "";
const $ = id => document.getElementById(id);
const esc = value => String(value || "").replace(/[&<>"']/g, c => ({
  "&":"&amp;", "<":"&lt;", ">":"&gt;", '"':"&quot;", "'":"&#39;"
}[c]));
async function xml(url) {
  const response = await fetch(url, { cache:"no-store" });
  if (!response.ok) throw new Error("HTTP " + response.status);
  const source = await response.text();
  const doc = new DOMParser().parseFromString(source, "application/xml");
  if (doc.querySelector("parsererror")) throw new Error("XML inválido");
  return doc;
}
async function init() {
  try {
    const doc = await xml(root + "categories.xml");
    cats = [...doc.querySelectorAll("category")].map(node => ({
      id:node.getAttribute("id"),
      label:node.getAttribute("label"),
      catalog:node.getAttribute("catalog")
    }));
    if (!cats.length) throw new Error("Catálogo vacío");
  } catch (error) {
    cats = [
      {id:"games",label:"Juegos",catalog:"games.xml"},
      {id:"homebrews",label:"Aplicaciones",catalog:"homebrews.xml"},
      {id:"ports",label:"Ports",catalog:"ports.xml"},
      {id:"fix",label:"Fixes",catalog:"fixes.xml"},
      {id:"credits",label:"Créditos",catalog:"credits.xml"}
    ];
  }
  renderNav();
  await selectCategory("games");
}
function renderNav() {
  const icons = {games:"▣",homebrews:"⌘",ports:"◈",fix:"⚙",credits:"✳"};
  $("category-nav").innerHTML = cats.map(category =>
    '<button type="button" data-id="' + esc(category.id) + '" class="' +
    (category.id === active ? "active" : "") + '">' +
    (icons[category.id] || "•") + '　' + esc(category.label) + '</button>'
  ).join("");
  document.querySelectorAll("#category-nav [data-id]").forEach(button => {
    button.addEventListener("click", () => selectCategory(button.dataset.id));
  });
}
async function selectCategory(id) {
  active = id;
  renderNav();
  const category = cats.find(item => item.id === id);
  $("catalog-title").textContent = category ? category.label : "Catálogo";
  $("catalog-grid").textContent = "Cargando...";
  $("load-error").hidden = true;
  $("empty").hidden = true;
  try {
    if (!category || !category.catalog) throw new Error("Categoría sin catálogo");
    const path = root + category.catalog;
    const url = new URL(path, document.baseURI);
    const doc = await xml(path);
    items = [...doc.querySelectorAll(id === "credits" ? "person,project" : "item")].map(node => {
      const get = key => node.querySelector(key)?.textContent.trim() || "";
      const coverText = get("cover");
      const cover = coverText ? new URL(coverText, url).href : "assets/covers/placeholder.svg";
      const download = get("downloadUrl");
      return {
        title:id === "credits" ? node.getAttribute("name") : get("title"),
        description:id === "credits" ? node.getAttribute("role") : get("description"),
        version:get("version"), size:get("size"), cover,
        license:get("license"), source:get("source"),
        type:get("type") || category.label,
        download:/^https:\/\//i.test(download) ? download : ""
      };
    }).filter(item => item.title);
    renderItems();
  } catch (error) {
    items = [];
    $("catalog-grid").innerHTML = "";
    $("item-count").textContent = "ERROR";
    $("load-error").hidden = false;
    $("empty").hidden = true;
    console.error("LUCXSTORE catalog:", error);
  }
}
function filteredItems() {
  const term = query.trim().toLocaleLowerCase();
  return items.filter(item => (item.title + " " + item.description + " " + item.type).toLocaleLowerCase().includes(term));
}
function renderItems() {
  const list = filteredItems();
  $("item-count").textContent = list.length + (list.length === 1 ? " ELEMENTO" : " ELEMENTOS");
  $("catalog-grid").innerHTML = list.map((item, index) =>
    '<article class="card" data-i="' + index + '" tabindex="0" role="button" aria-label="Ver ' + esc(item.title) + '">' +
      '<div class="cover-wrap"><img src="' + esc(item.cover) + '" alt="Carátula ilustrada de ' + esc(item.title) + '" loading="lazy"></div>' +
      '<div class="card-info"><div class="tag-row"><span class="tag">' + esc(item.type) + '</span><span class="source">' + esc(item.source || "CATÁLOGO") + '</span></div>' +
      '<h4>' + esc(item.title) + '</h4><p>' + esc(item.description) + '</p>' +
      '<div class="meta"><span>' + esc(item.version || "INFO") + '</span><span>' + esc(item.size || "FUENTE OFICIAL") + '</span></div></div></article>'
  ).join("");
  $("empty").hidden = list.length !== 0;
  $("catalog-grid").querySelectorAll(".card").forEach(card => {
    const open = () => showDetails(list[Number(card.dataset.i)]);
    card.addEventListener("click", open);
    card.addEventListener("keydown", event => {
      if (event.key === "Enter" || event.key === " ") { event.preventDefault(); open(); }
    });
    const image = card.querySelector("img");
    image.addEventListener("error", () => { image.src = "assets/covers/placeholder.svg"; }, {once:true});
  });
}
function showDetails(item) {
  if (!item) return;
  $("detail-body").innerHTML =
    '<img class="detail-cover" src="' + esc(item.cover) + '" alt="">' +
    '<div class="detail-tags"><span class="tag">' + esc(item.type) + '</span><span class="source">' + esc(item.source || "") + '</span></div>' +
    '<h2 class="detail-title">' + esc(item.title) + '</h2>' +
    '<p class="detail-text">' + esc(item.description) + '</p>' +
    '<p class="detail-text">Versión: ' + esc(item.version || "—") + ' · Tamaño: ' + esc(item.size || "—") + '</p>' +
    '<p class="detail-text">Licencia / requisitos: ' + esc(item.license || "Consultar fuente original") + '</p>' +
    (item.download ? '<a class="source-cta" href="' + esc(item.download) + '" target="_blank" rel="noopener noreferrer">ABRIR FUENTE OFICIAL ↗</a>' :
      '<p class="detail-note">Consultá la página oficial para ver los archivos disponibles y los requisitos.</p>');
  $("detail").showModal();
  const image = $("detail-body").querySelector("img");
  image.addEventListener("error", () => { image.src = "assets/covers/placeholder.svg"; }, {once:true});
}
$("search").addEventListener("input", event => { query = event.target.value; renderItems(); });
$("close").addEventListener("click", () => $("detail").close());
$("detail").addEventListener("click", event => {
  if (event.target === $("detail")) $("detail").close();
});
init();
