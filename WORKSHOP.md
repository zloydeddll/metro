# Metro в Мастерской Steam

- **Title**: `Metro — underground metro & motor handcar`
- **Tags**: `Vehicles`, `Structures`, `Scripts`, `Server`
- **Required Items**: VPPAdminTools (и Community Framework)
- **Preview**: `workshop/preview.jpg`
- **Папка для загрузки**: `@Metro` (`Addons\Drezina.pbo` + `.bisign`, `Keys\ZloyDed.bikey`, `mod.cpp` из `workshop\mod.cpp`)

## Описание (Steam BBCode)

```
[h1]Metro — метро и мотодрезина[/h1]

Метро под картой: админ ставит вход и выход командами из чата, мод сам строит бункер, лестницу, станцию, тоннель с рельсами и развязки. На станциях выдают мотодрезины.

[h2]Метро[/h2]
[list]
[*] вход-бункер с гермодверью, лестница, станция с платформой и колоннами
[*] тоннели с рельсами, под землёй темно — горят только красные аварийные маячки
[*] линии пересекаются: Т-развязки, кольца, съезды со стрелками
[*] всё сохраняется после рестарта
[/list]

[h2]Мотодрезина[/h2]
[list]
[*] берётся на терминале у станции, с полным баком
[*] W — газ, S — тормоз, R — назад, A/D на стрелках — выбор ветки
[*] модуль сзади: [b]лавочка[/b] на 4 места или [b]две бочки[/b] 10×10
[*] заправка канистрой, ремонт горелкой, наезд и столкновения с уроном
[*] заражённые не агрятся на дрезину и под землёй
[/list]

[h2]Для админа[/h2]
[b]/metro a[/b], [b]via[/b], [b]b[/b] — точки маршрута, [b]/metro build[/b] — построить, [b]/metro del[/b], [b]/metro list[/b], [b]/metro tp[/b], [b]/metro preset[/b] — готовая линия для Черноруси. [b]/rail[/b] — рельсы на поверхности. С модом [b]KPK[/b] — карта метро в админском КПК.

[h2]Установка[/h2]
[list]
[*] сервер и клиенты: [b]-mod=@Metro[/b], ключ из папки Keys — в keys сервера
[*] требуется VPPAdminTools
[*] DayZ 1.30
[/list]

[hr][/hr]
[b]Metro[/b] — an underground metro built from chat commands: bunker entrances, stations, rail tunnels and junctions, all persistent. Motor handcars from station terminals with a bench or barrel module. Server + client: -mod=@Metro. Requires VPPAdminTools.

Автор / Author: ZloyDed.dll
```
