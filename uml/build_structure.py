"""Строит component.png и deployment.png (UML 2.5) средствами Graphviz.
Запуск: python3 build_structure.py   (нужен пакет graphviz: команда dot)
Текстовые описания тех же диаграмм в PlantUML: src/component.puml, src/deployment.puml.
PlantUML в среде сборки недоступен (см. ADR-0007), поэтому растровые копии строятся этим скриптом
по той же структуре."""
import subprocess

FONT = "DejaVu Sans"
HEAD = f'''digraph G {{
  graph [fontname="{FONT}", fontsize=15, rankdir=LR, splines=true, nodesep=0.35, ranksep=0.9, pad=0.3, labelloc=t];
  node  [fontname="{FONT}", fontsize=12, style=filled, fillcolor="#FEFECE", color="#A80036"];
  edge  [fontname="{FONT}", fontsize=11, color="#A80036"];
'''


def comp(name, label, planned=False, ext=False):
    fill = "#EEEEEE" if planned or ext else "#FEFECE"
    style = 'filled,dashed' if planned else 'filled'
    return f'  {name} [shape=component, label="{label}", fillcolor="{fill}", style="{style}"];\n'


def iface(name, label):
    return f'  {name} [shape=circle, label="", width=0.22, fixedsize=true, fillcolor="white", xlabel="{label}", fontsize=11];\n'


def component_diagram():
    d = HEAD.replace("labelloc=t", "label=\"Диаграмма компонентов EasyTicket (UML 2.5)\", labelloc=t")
    d += '  User [shape=component, label="«actor»\\nБраузер пользователя", fillcolor="#EEEEEE"];\n'
    d += '  subgraph cluster_app {\n    label="«subsystem» EasyTicket (контейнер app)"; style="rounded"; color="#A80036"; fontname="%s";\n' % FONT
    for n, l, p in [("Web", "web\\n(web.py, templates)", 0), ("Api", "RestApi\\n(main.py, FastAPI)", 0),
                    ("Catalog", "catalog\\n(catalog.py)", 0), ("Res", "reservations\\n(reservations.py)", 0),
                    ("Auth", "auth\\n(auth.py)", 0), ("Orders", "orders\\n«planned, итерация 3»", 1),
                    ("Qr", "qr\\n«planned, итерация 3»", 1), ("Mail", "mail\\n«planned, итерация 3»", 1),
                    ("Core", "core\\n(db.py, config.py)", 0)]:
        d += "  " + comp(n, l, planned=bool(p))
    d += "  }\n"
    d += '  Pg [shape=cylinder, label="PostgreSQL\\n(SQLite в тестах)", fillcolor="#EEEEEE"];\n'
    d += comp("QrLib", "qrcode\\n(библиотека)", ext=True) + comp("Smtp", "mock SMTP\\n(MailHog)", ext=True)
    for n, l in [("IPages", "IPages"), ("IRest", "IRest"), ("ICatalog", "ICatalog"), ("IRes", "IReservations"),
                 ("IAuth", "IAuth"), ("IOrders", "IOrders"), ("IQr", "IQr"), ("IMail", "IMail"),
                 ("IStorage", "IStorage"), ("ISql", "ISql"), ("ISmtp", "ISmtp"), ("IQrLib", "IQrLib")]:
        d += iface(n, l)
    prov = [("Web", "IPages"), ("Api", "IRest"), ("Catalog", "ICatalog"), ("Res", "IRes"), ("Auth", "IAuth"),
            ("Orders", "IOrders"), ("Qr", "IQr"), ("Mail", "IMail"), ("Core", "IStorage"), ("Pg", "ISql"),
            ("Smtp", "ISmtp"), ("QrLib", "IQrLib")]
    for a, b in prov:  # предоставляемый интерфейс: линия с «леденцом»
        d += f"  {b} -> {a} [arrowhead=none];\n"  # направление «интерфейс -> поставщик» задаёт слои раскладки
    req = [("User", "IPages"), ("User", "IRest"), ("Api", "ICatalog"), ("Api", "IRes"), ("Api", "IAuth"),
           ("Api", "IOrders"), ("Api", "IPages"), ("Orders", "IRes"), ("Orders", "IQr"), ("Orders", "IMail"),
           ("Qr", "IQrLib"), ("Mail", "ISmtp"), ("Catalog", "IStorage"), ("Res", "IStorage"), ("Auth", "IStorage"),
           ("Orders", "IStorage"), ("Mail", "IStorage"), ("Core", "ISql")]
    for a, b in req:  # требуемый интерфейс: пунктир с открытой стрелкой («гнездо»)
        d += f"  {a} -> {b} [style=dashed, arrowhead=vee];\n"
    d += '  subgraph cluster_legend { label="Обозначения"; style="rounded"; color="#888888"; fontname="%s";\n' % FONT
    d += '    l1 [shape=plaintext, style="", label="сплошная линия с кружком — предоставляемый интерфейс\\nпунктир со стрелкой к кружку — требуемый интерфейс\\nпунктирный контур — запланировано; серый фон — внешний элемент"];\n  }\n'
    return d + "}\n"


def deployment_diagram():
    d = HEAD.replace("labelloc=t", "label=\"Диаграмма развёртывания EasyTicket (Docker Compose)\", labelloc=t")
    d += '  subgraph cluster_dev { label="«device» Устройство пользователя"; style=filled; fillcolor="#F4F4F4"; color="#A80036"; fontname="%s";\n' % FONT
    d += '    Browser [shape=box3d, label="«execution environment»\\nБраузер"];\n'
    d += '    Page [shape=note, label="«artifact»\\nevent.html + JS\\n(схема зала, корзина)"];\n    Page -> Browser [style=dashed, arrowhead=none];\n  }\n'
    d += '  subgraph cluster_host { label="«device» Хост Docker Compose"; style=filled; fillcolor="#F4F4F4"; color="#A80036"; fontname="%s";\n' % FONT
    d += '    App [shape=box3d, label="app\\n«container, python:3.12-slim»\\nпорт 8000"];\n'
    d += '    Pkg [shape=note, label="«artifact»\\neasyticket (src/easyticket/)"];\n'
    d += '    Req [shape=note, label="«artifact»\\nrequirements.txt\\nfastapi, uvicorn, jinja2, psycopg2"];\n'
    d += '    Comp [shape=component, label="«component»\\nEasyTicket"];\n'
    d += '    Db [shape=box3d, label="db\\n«container, postgres:16»\\nпорт 5432 (внутренний)"];\n'
    d += '    DbArt [shape=cylinder, label="БД easyticket"];\n'
    d += '    Mail [shape=box3d, label="smtp\\n«container, mailhog/mailhog»\\nпорты 1025, 8025"];\n'
    d += '    Mh [shape=note, label="«artifact»\\nMailHog"];\n'
    d += "    Pkg -> App [style=dashed, arrowhead=none]; Req -> App [style=dashed, arrowhead=none];\n"
    d += '    Pkg -> Comp [style=dashed, arrowhead=vee, label="«manifest»"];\n'
    d += "    DbArt -> Db [style=dashed, arrowhead=none]; Mh -> Mail [style=dashed, arrowhead=none];\n  }\n"
    d += '  Browser -> App [dir=both, arrowhead=none, arrowtail=none, label="HTTP :8000\\n(HTTPS на продуктивном хосте)"];\n'
    d += '  App -> Db [dir=both, arrowhead=none, arrowtail=none, label="TCP :5432\\nDATABASE_URL (psycopg2)"];\n'
    d += '  App -> Mail [dir=both, arrowhead=none, arrowtail=none, label="SMTP :1025"];\n'
    d += '  Browser -> Mail [dir=both, arrowhead=none, arrowtail=none, label="HTTP :8025\\n(просмотр писем, разработка)"];\n'
    d += '  Env [shape=note, fillcolor="white", label="Переменные окружения:\\nSECRET_KEY, ADMIN_PASSWORD,\\nDATABASE_URL"];\n  Env -> App [style=dotted, arrowhead=none];\n'
    return d + "}\n"


for name, fn in (("component", component_diagram), ("deployment", deployment_diagram)):
    dot = fn()
    open(f"src/{name}.dot", "w", encoding="utf-8").write(dot)
    subprocess.run(["dot", "-Tpng", "-Gdpi=170", f"src/{name}.dot", "-o", f"{name}.png"], check=True)
    print("ok", name)
