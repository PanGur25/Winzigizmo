# Winzigizmo

[English](README.md) · **Українська**

<p align="center">
  <img src="_Documents/gallery/gizmo.png" alt="Рух, обертання, масштаб"/>
</p>

Winzigizmo – невелика самостійна бібліотека гізмо, як у редакторах ігрових рушіїв. Нею рухають, обертають і масштабують
об'єкти в 3D. Написана на чистому C99, залежностей не має. Сама нічого не малює: щокадру віддає список 2D-фігур
і підписів у пікселях, а програма малює їх чим завгодно.

В основі – [tinygizmo](https://github.com/ddiakopoulos/tinygizmo), переписаний з C++11 на C. Екранні ручки зроблено
в дусі [ImGuizmo](https://github.com/CedricGuillemet/ImGuizmo).

## Можливості

- Рух уздовж осі, у площині та паралельно екрану
- Обертання навколо осей і навколо напряму погляду
- Масштаб уздовж осі, у площині та рівномірний
- Ручки завжди напохваті: та, що дивилася б від камери, переходить на інший бік своєї осі,
  стає блідішою, а її лінія – пунктирною
- Кільця з глибиною: дальній бік блідіший і лежить під ближнім
- Осі об'єкта або світу
- Будь-який набір ручок: `WINZIGIZMO_TRANSLATE`, `WINZIGIZMO_ROTATE`, `WINZIGIZMO_SCALE`, усе разом
  (`WINZIGIZMO_UNIVERSAL`) або окремі, наприклад `WINZIGIZMO_TRANSLATE_X | WINZIGIZMO_ROTATE_Y`
- Прив'язка до кроку для руху, обертання й масштабу: `g.snap`
- Розмір, товщина, кольори та підпис зі зміною: `g.style`
- Скасування перетягування з поверненням на початок: `frame.cancel`
- Кілька гізмо одночасно: на мишу реагує лише одна, найближча ручка
- Перспективна й ортографічна камера, будь-який діапазон глибини
- Матриці за стовпцями й за рядками, clip space з Y вгору або вниз, обернена глибина: `g.convention`
- Глибина кожної точки, щоб сцена могла закривати гізмо: `g.depths`

## Збірка

`build.bat` (потрібен MSVC) створює `build\winzigizmo.lib` і тести `build\winzigizmo_test.exe`.
Для іншого компілятора додай до проєкту всі `.c` з `src` разом із підпапками та вкажи `include` як шлях до заголовків.

## Використання

```c
#include "winzigizmo.h"

winzigizmo g;
winzigizmo_transform t = winzigizmo_transform_identity();

winzigizmo_init(&g); /* один раз */

/* щокадру */
winzigizmo_frame frame = {0};
frame.view = view; /* float[16], column-major, як в OpenGL */
frame.proj = proj;
frame.w = width;   /* область перегляду, пікселі */
frame.h = height;
frame.mouse_x = mouse_x;
frame.mouse_y = mouse_y;
frame.mouse_down = left_button;
frame.mouse_over = 1; /* 0, коли мишу накриває інтерфейс */

winzigizmo_begin(&g, &frame);
if (winzigizmo_manipulate(&g, winzigizmo_id("cube"),
        WINZIGIZMO_TRANSLATE, WINZIGIZMO_LOCAL, &t)) {
    /* t змінилося */
}

for (int i = 0; i < g.cmd_count; ++i) {
    const winzigizmo_cmd *c = &g.cmds[i];
    const winzigizmo_vec2 *p = g.points + c->first; /* c->count точок */
    switch (c->type) {
    case WINZIGIZMO_CMD_POLYGON:  /* залитий опуклий багатокутник */ break;
    case WINZIGIZMO_CMD_POLYLINE: /* лінія завтовшки c->thickness */ break;
    case WINZIGIZMO_CMD_TEXT:     /* c->text у точці p[0] */ break;
    }
}

winzigizmo_free(&g); /* наприкінці */
```

- Маєш матрицю 4x4 замість `winzigizmo_transform`? Тоді `winzigizmo_manipulate_matrix`. Скіс матриці зберігається.
- Масштаб уздовж осей світу скошує повернутий об'єкт. Це вміщує лише матриця; у `winzigizmo_transform` об'єкт зберігає
  свій оберт, змінюються тільки довжини його власних осей.
- Якщо матриці не такі, як в OpenGL, скажи про це один раз після `winzigizmo_init`:
  `g.convention = WINZIGIZMO_ROW_MAJOR | WINZIGIZMO_CLIP_Y_DOWN | WINZIGIZMO_REVERSED_Z`, лише потрібні.
- `winzigizmo_is_over` і `winzigizmo_is_using` кажуть, що миша зайнята гізмо: не вибирай тоді об'єкти й не крути камеру.
  Викликай їх після `winzigizmo_manipulate`.

## Що де лежить

| Місце | Що це |
|---|---|
| `include/winzigizmo.h` | Єдиний публічний заголовок |
| `src/winzigizmo.c` | Контекст і виклики на кожен кадр |
| `src/camera.*` | Камера: світ → екран, промені від миші |
| `src/math/` | Загальна математика: скаляри, вектори, кватерніони, перетворення |
| `src/handles/` | Ручки: де гізмо стоїть, які контури мають ручки |
| `src/interaction/` | Вибір ручки мишею, перетягування, застосування зміни |
| `src/draw/` | Список фігур і саме малювання |
| `tests/winzigizmo_test.c` | Тести із симульованою мишею |

Публічні назви починаються з `winzigizmo_` / `WINZIGIZMO_`, внутрішні функції, спільні для кількох файлів, – з `wz_`.

Зміни записано в [журналі змін](_Documents/CHANGELOG.ukr.md), плани – у [TODO](_Documents/TODO.ukr.md).

## Подяки

Winzigizmo виріс із [tinygizmo](https://github.com/ddiakopoulos/tinygizmo) Дімітрі Діакопулоса та учасників проєкту.
Сам tinygizmo спирався на приклади з [workbench](https://github.com/sgorsten/workbench).

## Ліцензія

На вибір: суспільне надбання ([Unlicense](https://unlicense.org)) або Boost Software License 1.0.
Повний текст – у файлі [LICENSE](LICENSE).
