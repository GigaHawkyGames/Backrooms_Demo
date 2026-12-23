"""
montar_materiais_unreal.py  -  Unreal Engine 5.8

UM script para todos os assets: os 15 predios (SM_Building_*) e o interior (SM_Int_*).
No Unreal: Tools > Execute Python Script... > escolher este ficheiro.

O que faz:
  1. Procura no projeto as texturas necessarias e importa da pasta Exports as que faltarem
     ou que tenham mudado desde a ultima vez.
  2. Cria 7 materiais-mestre (M_Soviet_*) e 28 instancias (MI_*), com as mesmas contas do Blender.
  3. Aplica as instancias nas malhas SM_Building_* e SM_Int_* ja importadas e nos atores do
     nivel que estiver aberto (abre o nivel onde puseste o interior antes de correr).
  4. Desliga o Nanite so nas malhas com decalques ou vidro transparente; nas outras, manda-o
     guardar a malha completa para o ray tracing (por defeito perde caixilhos e vidros).

Pode correr-se mais vezes. Materiais que ja existam NAO sao refeitos, por isso as tuas
alteracoes nas instancias mantem-se. Para refazer tudo do zero: RECRIAR = True.
"""
import hashlib
import os
import re
import unreal

# Versao adaptada a estrutura de pastas do projeto (/Game/Backrooms). Original na pasta Exports.
MESTRES_DIR = "/Game/Backrooms/Materials/Master"
EXTERIOR = "/Game/Backrooms/Environment/RealWorld/Residential/Shared"
INTERIOR = "/Game/Backrooms/Environment/RealWorld/Stairwells"
DESTINO = "/Game/Backrooms"


def pasta_de(nome, tipo):
    """'M_Int_*' e 'T_Int_*' sao do interior; o resto e partilhado pelos predios."""
    return (INTERIOR if "_Int_" in nome else EXTERIOR) + "/" + tipo


RECRIAR = False
MARCA = "Soviet_MD5"   # etiqueta na textura com a versao do PNG importado

EXPORTS = r"D:\_Blender&Assets\Blender\Exports"
PASTAS_TEX = [os.path.join(EXPORTS, p, "Textures")
              for p in ("Soviet_Residential_Pack_01", "Soviet_Building_Stairwell_01")]

MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
MP = unreal.MaterialProperty
ST = unreal.MaterialSamplerType
AVISOS = []


def log(t):
    unreal.log("[Soviet] " + t)


def aviso(t):
    AVISOS.append(t)
    unreal.log_warning("[Soviet] " + t)


# --------------------------------------------------------------------------- tabela dos materiais
def base(tex, **k):
    """Material normal: cor base, normal e ORM com o mesmo nome."""
    r = {"mestre": "Base", "tex": {"BC": tex + "_BC", "N": tex + "_N", "ORM": tex + "_ORM"}}
    r.update(k)
    return r


def interior(tex, sujidade=None, **k):
    s = {"Forca_AO": 0.55}
    b = {"Usar_Metal_do_ORM": True}
    if sujidade:
        s.update({"Sujidade_1": sujidade, "Sujidade_2": round(sujidade * 0.55, 5)})
        b["Usar_Sujidade_Interior"] = True
    return base(tex, num=s, sim=b, **k)


SEM_TOM = {"Usar_Vertex_Color": False}
MASCARA = {"Tom_So_Onde_Alfa": True}
FACHADA = {"BC": "T_Concrete_Main_BC", "N": "T_Concrete_Main_N", "ORM": "T_Concrete_Main_ORM",
           "Mascara": "T_Facade_Weathering_M"}

MATERIAIS = {
    # exterior
    "M_Balcony": base("T_Balcony", sim=MASCARA),
    "M_Painted_Metal": base("T_Painted_Metal", sim=MASCARA),
    "M_Window_Frame": base("T_Window_Frame", sim=MASCARA),
    "M_Entrance_Metal_Door": base("T_Entrance_Metal_Door", sim={"Tom_So_Onde_Alfa": True, "Usar_Metal_do_ORM": True}),
    "M_Roof": base("T_Roof", sim=SEM_TOM),
    "M_Exterior_Details": base("T_Exterior_Details", sim=SEM_TOM),
    "M_Window_Glass": base("T_Window_Glass", sim=SEM_TOM, num={"Forca_Normal": 0.25, "Especular": 0.75}),
    "M_Concrete_Base": base("T_Concrete_Base", sim=SEM_TOM),
    "M_Concrete_Base_Tinted": base("T_Concrete_Base", num={"Ganho_Tom": 2.0}),
    "M_Concrete_Main": {"mestre": "Betao", "tex": FACHADA, "num": {"Forca_Normal": 1.1}},
    "M_Concrete_Panel_Light": {"mestre": "Painel", "tex": FACHADA, "cor": {"Cor_Remendo": (0.47353, 0.45079, 0.36131)}},
    "M_Concrete_Panel_Dark": {"mestre": "Painel", "tex": FACHADA, "cor": {"Cor_Remendo": (0.06848, 0.06848, 0.06301)}},
    "M_Brick_Brown": {"mestre": "Tijolo", "tex": {"BC": "T_Brick_Brown_BC", "N": "T_Brick_Brown_N",
                                                  "ORM": "T_Brick_Brown_ORM", "Mascara": "T_Brick_Weathering_M"}},
    # interior
    "M_Int_Wall_A": interior("T_Int_Wall_A", 0.55),
    "M_Int_Wall_B": interior("T_Int_Wall_B", 0.55),
    "M_Int_Plaster": interior("T_Int_Plaster", 0.6),
    "M_Int_Terrazzo": interior("T_Int_Terrazzo", 0.4),
    "M_Int_Stair": interior("T_Int_Stair", 0.3),
    "M_Int_Concrete": interior("T_Int_Concrete", 0.3),
    "M_Int_Doors_AB": interior("T_Int_Doors_AB"),
    "M_Int_Doors_CD": interior("T_Int_Doors_CD"),
    "M_Int_Details": interior("T_Int_Details"),
    "M_Int_Elevator": interior("T_Int_Elevator"),
    "M_Int_Paint_Metal": interior("T_Int_PaintMetal"),
    "M_Int_Metal": {"mestre": "CorVertice", "num": {"Metal": 1.0, "Rugosidade": 0.34}},
    "M_Int_Lamp_Glass": {"mestre": "CorVertice", "num": {"Metal": 0.0, "Rugosidade": 0.38}},
    "M_Int_Decals": {"mestre": "Decalque", "tex": {"BCA": "T_Int_Decals_BCA"}},
    "M_Int_Window_Glass": {"mestre": "Vidro", "tex": {"BCA": "T_Int_Glass_BCA"}},
}
TRANSPARENTES = {"M_Int_Decals", "M_Int_Window_Glass"}


# --------------------------------------------------------------------------- texturas
def acertar_textura(t, nome):
    TC = unreal.TextureCompressionSettings
    if nome.endswith("_N"):
        srgb, comp = False, TC.TC_NORMALMAP
    elif nome.endswith(("_ORM", "_M")):
        srgb, comp = False, TC.TC_MASKS
    else:
        srgb, comp = True, TC.TC_DEFAULT
    mudou = False
    if t.get_editor_property("compression_settings") != comp:
        t.set_editor_property("compression_settings", comp)
        mudou = True
    if t.get_editor_property("srgb") != srgb:
        t.set_editor_property("srgb", srgb)
        mudou = True
    # as normais da pasta Exports ja estao em DirectX
    if nome.endswith("_N") and t.get_editor_property("flip_green_channel"):
        t.set_editor_property("flip_green_channel", False)
        mudou = True
    return mudou


def preparar_texturas():
    nomes = sorted({n for m in MATERIAIS.values() for n in m.get("tex", {}).values()} | {"T_Int_Macro_M"})
    existentes = {}
    for a in assets_da_classe("Texture2D"):
        existentes.setdefault(str(a.asset_name), str(a.package_name))
    tarefas, mapa, marcas = [], {}, {}
    for n in nomes:
        pasta = pasta_de(n, "Textures")
        if EAL.does_asset_exist(pasta + "/" + n):
            existentes[n] = pasta + "/" + n
        f = next((os.path.join(p, n + ".png") for p in PASTAS_TEX if os.path.isfile(os.path.join(p, n + ".png"))), None)
        if not f:
            if n not in existentes:
                aviso("Textura em falta: %s.png" % n)
            continue
        with open(f, "rb") as fx:
            marcas[n] = hashlib.md5(fx.read()).hexdigest()
        if n in existentes:   # so volta a importar se o PNG mudou desde a ultima vez
            t = EAL.load_asset(existentes[n])
            if t and EAL.get_metadata_tag(t, MARCA) == marcas[n]:
                continue
        else:
            existentes[n] = pasta + "/" + n
        t = unreal.AssetImportTask()
        t.filename, t.destination_name = f, n
        t.destination_path = existentes[n].rsplit("/", 1)[0]
        t.automated, t.save, t.replace_existing = True, False, True
        tarefas.append(t)
    if tarefas:
        TOOLS.import_asset_tasks(tarefas)
    for n in nomes:
        t = EAL.load_asset(existentes[n]) if n in existentes else None
        if not isinstance(t, unreal.Texture2D):
            aviso("Nao consegui carregar a textura " + n)
            continue
        nova = n in {str(x.destination_name) for x in tarefas}
        if nova:
            EAL.set_metadata_tag(t, MARCA, marcas[n])
        if acertar_textura(t, n) or nova:
            EAL.save_loaded_asset(t, False)
        mapa[n] = t
    log("Texturas: %d prontas, %d importadas agora" % (len(mapa), len(tarefas)))
    return mapa


def assets_da_classe(classe):
    reg = unreal.AssetRegistryHelpers.get_asset_registry()
    reg.scan_paths_synchronous(["/Game"])
    return reg.get_assets_by_class(unreal.TopLevelAssetPath("/Script/Engine", classe))


# --------------------------------------------------------------------------- construtor de grafos
class Grafo:
    """Cada valor e um par (expressao, nome da saida). As contas sao as mesmas dos nos do Blender."""

    def __init__(self, mat, tex):
        self.m, self.tex, self.n = mat, tex, 0

    def no(self, classe, **props):
        self.n += 1
        e = MEL.create_material_expression(self.m, getattr(unreal, "MaterialExpression" + classe),
                                           -2600 + (self.n % 12) * 210, -900 + (self.n // 12) * 260)
        for k, v in props.items():
            e.set_editor_property(k, v)
        return e

    def liga(self, a, e, pino):
        if not MEL.connect_material_expressions(a[0], a[1], e, pino):
            raise RuntimeError("Ligacao falhou em %s: %s.%s" % (self.m.get_name(), e.get_class().get_name(), pino))

    def op(self, classe, a, b, pa="A", pb="B"):
        e = self.no(classe)
        self.liga(a, e, pa)
        self.liga(b, e, pb)
        return (e, "")

    def mul(self, a, b): return self.op("Multiply", a, b)
    def add(self, a, b): return self.op("Add", a, b)
    def sub(self, a, b): return self.op("Subtract", a, b)
    def junta(self, a, b): return self.op("AppendVector", a, b)

    def satura(self, a):
        e = self.no("Saturate")
        self.liga(a, e, "")
        return (e, "")

    def lerp(self, a, b, f):
        e = self.no("LinearInterpolate")
        self.liga(a, e, "A")
        self.liga(b, e, "B")
        self.liga(f, e, "Alpha")
        return (e, "")

    def escurece(self, a, b, f):
        """No Mix em modo Multiply do Blender: a -> a*b conforme o fator."""
        return self.lerp(a, self.mul(a, b), f)

    def c(self, v): return (self.no("Constant", r=v), "")
    def c3(self, r, g, b): return (self.no("Constant3Vector", constant=unreal.LinearColor(r, g, b, 1)), "")

    def num(self, nome, v, grupo="Geral"):
        return (self.no("ScalarParameter", parameter_name=nome, default_value=v, group=grupo), "")

    def cor(self, nome, r, g, b, grupo="Sujidade"):
        return (self.no("VectorParameter", parameter_name=nome, default_value=unreal.LinearColor(r, g, b, 1), group=grupo), "")

    def troca(self, nome, sim, nao, v, grupo="Opcoes"):
        e = self.no("StaticSwitchParameter", parameter_name=nome, default_value=v, group=grupo)
        self.liga(sim, e, "True")
        self.liga(nao, e, "False")
        return (e, "")

    def uv(self, canal): return (self.no("TextureCoordinate", coordinate_index=canal), "")

    def separa(self, a, r=False, g=False, b=False):
        e = self.no("ComponentMask", r=r, g=g, b=b, a=False)
        self.liga(a, e, "")
        return (e, "")

    def amostra(self, nome, textura, tipo, uv=None):
        e = self.no("TextureSampleParameter2D", parameter_name=nome, texture=self.tex[textura],
                    sampler_type=tipo, group="Texturas")
        if uv:
            self.liga(uv, e, "UVs")
        return e

    def sai(self, a, prop):
        if not MEL.connect_material_property(a[0], a[1], prop):
            raise RuntimeError("Saida falhou em " + self.m.get_name())

    # blocos comuns
    def comuns(self, bc, n, orm):
        self.bc = self.amostra("BC", bc, ST.SAMPLERTYPE_COLOR)
        self.orm = self.amostra("ORM", orm, ST.SAMPLERTYPE_MASKS)
        nm = self.amostra("N", n, ST.SAMPLERTYPE_NORMAL)
        self.vc = self.no("VertexColor")
        self.sai(self.lerp(self.c3(0, 0, 1), (nm, "RGB"), self.num("Forca_Normal", 1.0)), MP.MP_NORMAL)
        self.sai(self.satura(self.mul((self.orm, "G"), self.num("Multiplicar_Rugosidade", 1.0))), MP.MP_ROUGHNESS)
        self.sai(self.num("Especular", 0.5), MP.MP_SPECULAR)

    def fecha(self, cor, ao):
        self.sai(self.escurece(cor, (self.orm, "R"), self.num("Forca_AO", ao)), MP.MP_BASE_COLOR)


def g_base(g):
    g.comuns("T_Roof_BC", "T_Roof_N", "T_Roof_ORM")
    tom = g.mul((g.vc, ""), g.num("Ganho_Tom", 1.0))
    tom = g.troca("Tom_So_Onde_Alfa", g.lerp(g.c3(1, 1, 1), tom, (g.bc, "A")), tom, False)
    cor = g.troca("Usar_Vertex_Color", g.mul((g.bc, "RGB"), tom), (g.bc, "RGB"), True)
    # sujidade do interior: projetada pela posicao no mundo (o Blender usa metros e o Y ao contrario)
    p = (g.no("WorldPosition"), "")
    x, y, z = g.separa(p, r=True), g.separa(p, g=True), g.separa(p, b=True)
    uv = g.junta(g.mul(g.sub(x, y), g.c(0.0013)), g.sub(g.c(1.0), g.mul(z, g.c(0.00171))))
    mk = g.amostra("Mascara_Interior", "T_Int_Macro_M", ST.SAMPLERTYPE_MASKS, uv)
    s = g.escurece(cor, g.cor("Cor_Sujidade_1", .62, .6, .55), g.satura(g.mul((mk, "R"), g.num("Sujidade_1", .5, "Sujidade"))))
    s = g.escurece(s, g.cor("Cor_Sujidade_2", .5, .44, .33), g.satura(g.mul((mk, "B"), g.num("Sujidade_2", .275, "Sujidade"))))
    g.fecha(g.troca("Usar_Sujidade_Interior", s, cor, False), 0.6)
    g.sai(g.troca("Usar_Metal_do_ORM", (g.orm, "B"), g.c(0.0), False), MP.MP_METALLIC)


def g_painel(g):
    g.comuns("T_Concrete_Main_BC", "T_Concrete_Main_N", "T_Concrete_Main_ORM")
    k = g.amostra("Mascara", "T_Facade_Weathering_M", ST.SAMPLERTYPE_MASKS, g.uv(1))
    a = g.mul((g.vc, "A"), g.num("Sujidade", 1.0, "Sujidade"))
    f = lambda canal, v: g.satura(g.mul(g.mul((k, canal), g.c(v)), a))
    c = g.mul((g.bc, "RGB"), (g.vc, ""))
    c = g.lerp(c, g.mul((g.bc, "RGB"), g.cor("Cor_Desbotada", .62, .61, .6)), f("G", .34))
    c = g.escurece(c, g.cor("Cor_Escorridos", .36, .3, .225), f("R", 1.0))
    c = g.escurece(c, g.cor("Cor_Musgo", .34, .37, .27), f("B", .8))
    c = g.lerp(c, g.cor("Cor_Remendo", .47353, .45079, .36131), g.mul((k, "A"), g.c(.8)))
    g.fecha(c, 0.6)


def g_betao(g):
    g.comuns("T_Concrete_Main_BC", "T_Concrete_Main_N", "T_Concrete_Main_ORM")
    k = g.amostra("Mascara", "T_Facade_Weathering_M", ST.SAMPLERTYPE_MASKS, g.uv(1))
    q = g.num("Sujidade", 1.0, "Sujidade")
    f = lambda canal, v: g.satura(g.mul(g.mul((k, canal), g.c(v)), q))
    c = g.mul((g.bc, "RGB"), (g.vc, ""))
    c = g.lerp(c, g.lerp(c, g.c3(1, 1, 1), g.c(.1)), f("G", 1.0))
    c = g.escurece(c, g.cor("Cor_Escorridos", .3, .28, .245), f("R", 1.0))
    c = g.escurece(c, g.cor("Cor_Musgo", .34, .37, .27), f("B", .8))
    c = g.lerp(c, g.cor("Cor_Remendo", .082, .074, .064), g.mul((k, "A"), g.c(.8)))
    g.fecha(c, 0.6)


def g_tijolo(g):
    g.comuns("T_Brick_Brown_BC", "T_Brick_Brown_N", "T_Brick_Brown_ORM")
    a = g.mul((g.vc, "A"), g.num("Sujidade", 1.0, "Sujidade"))
    k = g.amostra("Mascara", "T_Brick_Weathering_M", ST.SAMPLERTYPE_MASKS, g.uv(1))
    # segunda leitura, em escala grande (0.17 x 0.21), com o V invertido como no Blender
    uv = g.uv(0)
    uv = g.junta(g.mul(g.separa(uv, r=True), g.c(.17)), g.add(g.mul(g.separa(uv, g=True), g.c(.21)), g.c(.79)))
    k2 = g.amostra("Mascara", "T_Brick_Weathering_M", ST.SAMPLERTYPE_MASKS, uv)
    macro = g.mul(g.satura(g.mul(g.sub((k2, "G"), g.c(.36)), g.c(1 / .38))), g.c(.8))
    c = g.mul((g.bc, "RGB"), (g.vc, ""))
    c = g.escurece(c, g.cor("Cor_Manchas", .5, .45, .4), g.satura(g.mul(macro, a)))
    c = g.escurece(c, g.cor("Cor_Escorridos", .38, .33, .28), g.satura(g.mul((k, "R"), a)))
    c = g.lerp(c, g.cor("Cor_Sais", .4, .35, .29), g.satura(g.mul(g.mul((k, "A"), g.c(.32)), a)))
    g.fecha(c, 0.6)


def g_corvertice(g):
    g.sai((g.no("VertexColor"), ""), MP.MP_BASE_COLOR)
    g.sai(g.num("Metal", 0.0), MP.MP_METALLIC)
    g.sai(g.num("Rugosidade", 0.35), MP.MP_ROUGHNESS)


def g_decalque(g):
    t = g.amostra("BCA", "T_Int_Decals_BCA", ST.SAMPLERTYPE_COLOR)
    g.sai((t, "RGB"), MP.MP_BASE_COLOR)
    g.sai(g.satura(g.mul((t, "A"), g.num("Opacidade", 1.0))), MP.MP_OPACITY)
    g.sai(g.num("Rugosidade", 0.8), MP.MP_ROUGHNESS)


def g_vidro(g):
    t = g.amostra("BCA", "T_Int_Glass_BCA", ST.SAMPLERTYPE_COLOR)
    g.sai((t, "RGB"), MP.MP_BASE_COLOR)
    g.sai(g.satura(g.mul((t, "A"), g.num("Opacidade", 1.0))), MP.MP_OPACITY)
    g.sai(g.num("Rugosidade", 0.12), MP.MP_ROUGHNESS)
    g.sai(g.num("Especular", 0.5), MP.MP_SPECULAR)


MESTRES = {
    "Base": (g_base, {}), "Painel": (g_painel, {}), "Betao": (g_betao, {}), "Tijolo": (g_tijolo, {}),
    "CorVertice": (g_corvertice, {}),
    # decalque de malha: recebe a luz da parede onde esta (precisa de r.DBuffer=True, que e o normal)
    "Decalque": (g_decalque, {"material_domain": unreal.MaterialDomain.MD_DEFERRED_DECAL,
                              "blend_mode": unreal.BlendMode.BLEND_TRANSLUCENT}),
    "Vidro": (g_vidro, {"blend_mode": unreal.BlendMode.BLEND_TRANSLUCENT,
                        "translucency_lighting_mode": unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING}),
}


def criar(nome, pasta, classe, fabrica):
    """Devolve (asset, novo?). Respeita o que ja existe, exceto com RECRIAR."""
    c = pasta + "/" + nome
    if EAL.does_asset_exist(c):
        a = EAL.load_asset(c)
        if isinstance(a, classe):
            return a, RECRIAR
        raise RuntimeError("Ja existe outro asset com o nome " + c)
    return TOOLS.create_asset(nome, pasta, classe, fabrica), True


def criar_materiais(tex):
    mestres, inst, novos = {}, {}, 0
    for n, (monta, props) in MESTRES.items():
        m, novo = criar("M_Soviet_" + n, MESTRES_DIR, unreal.Material, unreal.MaterialFactoryNew())
        if novo:
            MEL.delete_all_material_expressions(m)
            for k, v in props.items():
                m.set_editor_property(k, v)
            if n not in ("Decalque", "Vidro"):
                MEL.set_base_material_usage(m, unreal.MaterialUsage.MATUSAGE_NANITE)
            monta(Grafo(m, tex))
            MEL.recompile_material(m)
            EAL.save_loaded_asset(m, False)
        mestres[n] = m
    for n, d in MATERIAIS.items():
        i, novo = criar("MI_" + n[2:], pasta_de(n, "Materials"), unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        if novo:
            novos += 1
            MEL.set_material_instance_parent(i, mestres[d["mestre"]])
            for k, v in d.get("sim", {}).items():
                MEL.set_material_instance_static_switch_parameter_value(i, k, v)
            for k, v in d.get("tex", {}).items():
                MEL.set_material_instance_texture_parameter_value(i, k, tex[v])
            for k, v in d.get("num", {}).items():
                MEL.set_material_instance_scalar_parameter_value(i, k, v)
            for k, v in d.get("cor", {}).items():
                MEL.set_material_instance_vector_parameter_value(i, k, unreal.LinearColor(v[0], v[1], v[2], 1))
            MEL.update_material_instance(i)
            EAL.save_loaded_asset(i, False)
        inst[n] = i
    log("Materiais: %d mestres, %d instancias (%d novas)" % (len(mestres), len(inst), novos))
    return inst


# --------------------------------------------------------------------------- aplicar nas malhas
PADRAO = re.compile(r"^SM_(Building_[A-E]_0[1-3]|Int_.+)$")


def chave_de(nome, inst):
    """'M_Roof', 'M_Roof_1'... -> 'M_Roof'; None se nao for um dos nossos."""
    for c in (nome, re.sub(r"_\d+$", "", nome)):
        if c in inst:
            return c
    return None


def aplicar(inst):
    predios, interior_n, slots = set(), set(), 0   # nomes, para nao contar copias noutras pastas
    for a in assets_da_classe("StaticMesh"):
        nome = str(a.asset_name)
        if not PADRAO.match(nome):
            continue
        sm = a.get_asset()
        mudou, transparente, usados = False, False, 0
        for i, s in enumerate(sm.get_editor_property("static_materials")):
            chave = chave_de(str(s.material_slot_name), inst)
            if not chave:
                aviso("%s: slot desconhecido '%s'" % (nome, s.material_slot_name))
                continue
            usados += 1
            transparente |= chave in TRANSPARENTES
            if s.material_interface != inst[chave]:
                sm.set_material(i, inst[chave])
                mudou = True
        # O Nanite por defeito simplifica a malha de recurso (usada no ray tracing, nos reflexos e na
        # colisao complexa) e nestas malhas low-poly isso apaga caixilhos e vidros. Fica completa.
        ns = sm.get_editor_property("nanite_settings")
        antes = (ns.enabled, ns.fallback_target, ns.fallback_percent_triangles, ns.fallback_relative_error)
        ns.enabled = ns.enabled and not transparente
        ns.fallback_target = unreal.NaniteFallbackTarget.PERCENT_TRIANGLES
        ns.fallback_percent_triangles = 1.0
        ns.fallback_relative_error = 0.0
        if antes != (ns.enabled, ns.fallback_target, ns.fallback_percent_triangles, ns.fallback_relative_error):
            sub = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
            if sub:
                sub.set_nanite_settings(sm, ns, True)
            else:   # em linha de comandos nao ha subsistemas do editor
                sm.set_editor_property("nanite_settings", ns)
            mudou = True
        if mudou:
            EAL.save_loaded_asset(sm, False)
        slots += usados
        if nome.startswith("SM_Building"):
            predios.add(nome)
        else:
            interior_n.add(nome)
    log("Malhas: %d predios e %d pecas do interior, %d slots com material" % (len(predios), len(interior_n), slots))
    return len(predios), len(interior_n)


def aplicar_no_nivel(inst):
    """O Import Into Level grava os materiais em cada ator, e esses mandam mais do que os da malha.
    So troca os que vieram da importacao (M_*); materiais escolhidos por ti ficam como estao."""
    sub = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem) or unreal.EditorLevelLibrary
    mundo = sub.get_editor_world()
    if not mundo:
        return 0
    atores = 0
    with unreal.ScopedEditorTransaction("Materiais Soviet"):
        for a in unreal.GameplayStatics.get_all_actors_of_class(mundo, unreal.Actor):
            tocou = False
            for c in a.get_components_by_class(unreal.StaticMeshComponent):
                sm = c.get_editor_property("static_mesh")
                if not sm or not PADRAO.match(sm.get_name()):
                    continue
                for i, m in enumerate(c.get_editor_property("override_materials")):
                    chave = chave_de(m.get_name(), inst) if m else None
                    if chave:
                        if not tocou:
                            a.modify()
                        c.set_material(i, inst[chave])
                        tocou = True
            atores += tocou
    log("Nivel aberto: %d atores atualizados" % atores)
    return atores


def main():
    with unreal.ScopedSlowTask(3, "A montar os materiais dos predios sovieticos...") as t:
        t.make_dialog(False)
        t.enter_progress_frame(1, "Texturas")
        tex = preparar_texturas()
        if AVISOS:
            raise RuntimeError("Faltam texturas. A pasta Exports tem de estar completa: " + EXPORTS)
        t.enter_progress_frame(1, "Materiais")
        inst = criar_materiais(tex)
        t.enter_progress_frame(1, "Malhas")
        p, i = aplicar(inst)
        n = aplicar_no_nivel(inst)
    txt = "Materiais prontos em %s.\n\nAplicados em %d de 15 predios e em %d pecas do interior (a versao atual tem 105)." % (DESTINO, p, i)
    if p < 15 or i < 105:
        txt += "\n\nImporta os FBX que faltam e volta a correr este script."
    if n:
        txt += "\n\n%d atores do nivel aberto foram atualizados: grava o nivel (Ctrl+S)." % n
    if AVISOS:
        txt += "\n\nAvisos:\n- " + "\n- ".join(AVISOS[:8])
    log(txt.replace("\n", " "))
    if not unreal.SystemLibrary.is_unattended():
        unreal.EditorDialog.show_message("Materiais Soviet", txt, unreal.AppMsgType.OK)


main()
