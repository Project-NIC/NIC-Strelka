<div align="center">

<img src="NIC-Strelka.jpg" width="420"/>

★ N.I.C. ★

# NIC-Strelka

[English](README.md) · [Čeština](README.cs.md) · **Русский**

**Движение животного для ветеринарного осмотра** — маленькие блоки, закреплённые на ногах, туловище
и голове собаки, лошади или коровы, записывают, как движется животное, каждый блок — по одному
общему времени, так что каждую ногу, туловище и голову можно положить рядом, шаг за шагом. Вживую —
на телефоне ветеринара, куда достаёт радио, а вся запись — потом.

[![License: MIT](https://img.shields.io/badge/License-MIT-red.svg)](https://opensource.org/licenses/MIT)
[![License: CERN-OHL-P v2](https://img.shields.io/badge/License-CERN--OHL--P%20v2-red.svg)](https://ohwr.org/cern_ohl_p_v2.txt)
![Version: 0.9 — concept](https://img.shields.io/badge/version-0.9%20concept-blue.svg)

</div>

> ⚠️ **Концепция 0.9:** проект на бумаге, платы, описанные для рисования, каждый блок отдельно —
> Belka, [Kryska](kryska/README.md), маленькая Belka, и Povodok, — прошивка собрана под SDK для
> каждого, чередование ESB по способу Nordic, основа приложения на Flutter с шестью меню, калибровку
> считает сама Belka, запись в формате MUF из NIC-SDK и журнал запусков в каждом блоке; на железе
> ещё ничего не запускалось; проект ждёт плат, на которых запустится. Нарисованные платы придут
> после версии 0.9.

> ⚠️ **Правила радиосвязи — прочтите до включения.** Strelka передаёт на 2,4 ГГц, а Povodok — по
> Wi-Fi на 5 ГГц как клиент: настройте точку доступа, к которой он подключается, на свою страну и на
> 5 ГГц. Правила Чешской Республики и ЕС, в цитатах, — в [`REGULATIONS.md`](REGULATIONS.md); в
> других местах — правила национального ведомства.

## Что это

Набор одинаковых блоков, от одного до тридцати двух, закреплённых на животном липучкой, на ремне или
копытном башмаке. В каждом — датчик движения, радио со своим процессором, карта на весь осмотр и
аккумулятор не меньше чем на пятнадцать минут. От одного до четырёх Povodok вокруг животного дают
набору время и передают то, что он измеряет, телефону или компьютеру.

**Всё на животном:** ни камеры, ни дорожки. **Один набор для любого животного**, подстроенный
числом блоков. **Только движение:** Strelka не следит, куда идёт животное.

**На замену продаваемым сегодня дешёвым наборам датчиков** — по их цене или ниже, если получится,
и в любом случае лучше.

## Вы это знаете?

Пока ничего не построено, поэтому ответ ещё может изменить проект. Хватит одной фразы, даже «не
стоит того». Для GitHub нужна учётная запись, для почты — нет.

- **Вы обследуете хромых лошадей или собак?** Что вы хотите видеть на телефоне, стоя рядом с
  животным?
  → [ответить на GitHub](https://github.com/Project-NIC/NIC-Strelka/issues/new?title=NIC-Strelka%3A%20%D0%92%D1%8B%20%D0%BE%D0%B1%D1%81%D0%BB%D0%B5%D0%B4%D1%83%D0%B5%D1%82%D0%B5%20%D1%85%D1%80%D0%BE%D0%BC%D1%8B%D1%85%20%D0%BB%D0%BE%D1%88%D0%B0%D0%B4%D0%B5%D0%B9%20%D0%B8%D0%BB%D0%B8%20%D1%81%D0%BE%D0%B1%D0%B0%D0%BA%3F&body=%D0%92%D1%8B%20%D0%BE%D0%B1%D1%81%D0%BB%D0%B5%D0%B4%D1%83%D0%B5%D1%82%D0%B5%20%D1%85%D1%80%D0%BE%D0%BC%D1%8B%D1%85%20%D0%BB%D0%BE%D1%88%D0%B0%D0%B4%D0%B5%D0%B9%20%D0%B8%D0%BB%D0%B8%20%D1%81%D0%BE%D0%B1%D0%B0%D0%BA%3F%20%D0%A7%D1%82%D0%BE%20%D0%B2%D1%8B%20%D1%85%D0%BE%D1%82%D0%B8%D1%82%D0%B5%20%D0%B2%D0%B8%D0%B4%D0%B5%D1%82%D1%8C%20%D0%BD%D0%B0%20%D1%82%D0%B5%D0%BB%D0%B5%D1%84%D0%BE%D0%BD%D0%B5%2C%20%D1%81%D1%82%D0%BE%D1%8F%20%D1%80%D1%8F%D0%B4%D0%BE%D0%BC%20%D1%81%20%D0%B6%D0%B8%D0%B2%D0%BE%D1%82%D0%BD%D1%8B%D0%BC%3F%0A%0A%D0%9E%D1%82%D0%B2%D0%B5%D1%82%3A%20) · [по почте](mailto:n.i.c.laboratories@gmail.com?subject=NIC-Strelka%3A%20%D0%92%D1%8B%20%D0%BE%D0%B1%D1%81%D0%BB%D0%B5%D0%B4%D1%83%D0%B5%D1%82%D0%B5%20%D1%85%D1%80%D0%BE%D0%BC%D1%8B%D1%85%20%D0%BB%D0%BE%D1%88%D0%B0%D0%B4%D0%B5%D0%B9%20%D0%B8%D0%BB%D0%B8%20%D1%81%D0%BE%D0%B1%D0%B0%D0%BA%3F&body=%D0%92%D1%8B%20%D0%BE%D0%B1%D1%81%D0%BB%D0%B5%D0%B4%D1%83%D0%B5%D1%82%D0%B5%20%D1%85%D1%80%D0%BE%D0%BC%D1%8B%D1%85%20%D0%BB%D0%BE%D1%88%D0%B0%D0%B4%D0%B5%D0%B9%20%D0%B8%D0%BB%D0%B8%20%D1%81%D0%BE%D0%B1%D0%B0%D0%BA%3F%20%D0%A7%D1%82%D0%BE%20%D0%B2%D1%8B%20%D1%85%D0%BE%D1%82%D0%B8%D1%82%D0%B5%20%D0%B2%D0%B8%D0%B4%D0%B5%D1%82%D1%8C%20%D0%BD%D0%B0%20%D1%82%D0%B5%D0%BB%D0%B5%D1%84%D0%BE%D0%BD%D0%B5%2C%20%D1%81%D1%82%D0%BE%D1%8F%20%D1%80%D1%8F%D0%B4%D0%BE%D0%BC%20%D1%81%20%D0%B6%D0%B8%D0%B2%D0%BE%D1%82%D0%BD%D1%8B%D0%BC%3F%0A%0A%D0%9E%D1%82%D0%B2%D0%B5%D1%82%3A%20)
- **Вы надеваете животным бинты, ботинки или датчики?** Что держится на ноге так, чтобы животное
  это не сгрызло и не сбросило?
  → [ответить на GitHub](https://github.com/Project-NIC/NIC-Strelka/issues/new?title=NIC-Strelka%3A%20%D0%92%D1%8B%20%D0%BD%D0%B0%D0%B4%D0%B5%D0%B2%D0%B0%D0%B5%D1%82%D0%B5%20%D0%B6%D0%B8%D0%B2%D0%BE%D1%82%D0%BD%D1%8B%D0%BC%20%D0%B1%D0%B8%D0%BD%D1%82%D1%8B%2C%20%D0%B1%D0%BE%D1%82%D0%B8%D0%BD%D0%BA%D0%B8%20%D0%B8%D0%BB%D0%B8%20%D0%B4%D0%B0%D1%82%D1%87%D0%B8%D0%BA%D0%B8%3F&body=%D0%92%D1%8B%20%D0%BD%D0%B0%D0%B4%D0%B5%D0%B2%D0%B0%D0%B5%D1%82%D0%B5%20%D0%B6%D0%B8%D0%B2%D0%BE%D1%82%D0%BD%D1%8B%D0%BC%20%D0%B1%D0%B8%D0%BD%D1%82%D1%8B%2C%20%D0%B1%D0%BE%D1%82%D0%B8%D0%BD%D0%BA%D0%B8%20%D0%B8%D0%BB%D0%B8%20%D0%B4%D0%B0%D1%82%D1%87%D0%B8%D0%BA%D0%B8%3F%20%D0%A7%D1%82%D0%BE%20%D0%B4%D0%B5%D1%80%D0%B6%D0%B8%D1%82%D1%81%D1%8F%20%D0%BD%D0%B0%20%D0%BD%D0%BE%D0%B3%D0%B5%20%D1%82%D0%B0%D0%BA%2C%20%D1%87%D1%82%D0%BE%D0%B1%D1%8B%20%D0%B6%D0%B8%D0%B2%D0%BE%D1%82%D0%BD%D0%BE%D0%B5%20%D1%8D%D1%82%D0%BE%20%D0%BD%D0%B5%20%D1%81%D0%B3%D1%80%D1%8B%D0%B7%D0%BB%D0%BE%20%D0%B8%20%D0%BD%D0%B5%20%D1%81%D0%B1%D1%80%D0%BE%D1%81%D0%B8%D0%BB%D0%BE%3F%0A%0A%D0%9E%D1%82%D0%B2%D0%B5%D1%82%3A%20) · [по почте](mailto:n.i.c.laboratories@gmail.com?subject=NIC-Strelka%3A%20%D0%92%D1%8B%20%D0%BD%D0%B0%D0%B4%D0%B5%D0%B2%D0%B0%D0%B5%D1%82%D0%B5%20%D0%B6%D0%B8%D0%B2%D0%BE%D1%82%D0%BD%D1%8B%D0%BC%20%D0%B1%D0%B8%D0%BD%D1%82%D1%8B%2C%20%D0%B1%D0%BE%D1%82%D0%B8%D0%BD%D0%BA%D0%B8%20%D0%B8%D0%BB%D0%B8%20%D0%B4%D0%B0%D1%82%D1%87%D0%B8%D0%BA%D0%B8%3F&body=%D0%92%D1%8B%20%D0%BD%D0%B0%D0%B4%D0%B5%D0%B2%D0%B0%D0%B5%D1%82%D0%B5%20%D0%B6%D0%B8%D0%B2%D0%BE%D1%82%D0%BD%D1%8B%D0%BC%20%D0%B1%D0%B8%D0%BD%D1%82%D1%8B%2C%20%D0%B1%D0%BE%D1%82%D0%B8%D0%BD%D0%BA%D0%B8%20%D0%B8%D0%BB%D0%B8%20%D0%B4%D0%B0%D1%82%D1%87%D0%B8%D0%BA%D0%B8%3F%20%D0%A7%D1%82%D0%BE%20%D0%B4%D0%B5%D1%80%D0%B6%D0%B8%D1%82%D1%81%D1%8F%20%D0%BD%D0%B0%20%D0%BD%D0%BE%D0%B3%D0%B5%20%D1%82%D0%B0%D0%BA%2C%20%D1%87%D1%82%D0%BE%D0%B1%D1%8B%20%D0%B6%D0%B8%D0%B2%D0%BE%D1%82%D0%BD%D0%BE%D0%B5%20%D1%8D%D1%82%D0%BE%20%D0%BD%D0%B5%20%D1%81%D0%B3%D1%80%D1%8B%D0%B7%D0%BB%D0%BE%20%D0%B8%20%D0%BD%D0%B5%20%D1%81%D0%B1%D1%80%D0%BE%D1%81%D0%B8%D0%BB%D0%BE%3F%0A%0A%D0%9E%D1%82%D0%B2%D0%B5%D1%82%3A%20)
- **Вы изучаете движение животных?** Нужна ли вам сила удара копыта или достаточно знать, когда
  нога коснулась земли и когда оторвалась?
  → [ответить на GitHub](https://github.com/Project-NIC/NIC-Strelka/issues/new?title=NIC-Strelka%3A%20%D0%92%D1%8B%20%D0%B8%D0%B7%D1%83%D1%87%D0%B0%D0%B5%D1%82%D0%B5%20%D0%B4%D0%B2%D0%B8%D0%B6%D0%B5%D0%BD%D0%B8%D0%B5%20%D0%B6%D0%B8%D0%B2%D0%BE%D1%82%D0%BD%D1%8B%D1%85%3F&body=%D0%92%D1%8B%20%D0%B8%D0%B7%D1%83%D1%87%D0%B0%D0%B5%D1%82%D0%B5%20%D0%B4%D0%B2%D0%B8%D0%B6%D0%B5%D0%BD%D0%B8%D0%B5%20%D0%B6%D0%B8%D0%B2%D0%BE%D1%82%D0%BD%D1%8B%D1%85%3F%20%D0%9D%D1%83%D0%B6%D0%BD%D0%B0%20%D0%BB%D0%B8%20%D0%B2%D0%B0%D0%BC%20%D1%81%D0%B8%D0%BB%D0%B0%20%D1%83%D0%B4%D0%B0%D1%80%D0%B0%20%D0%BA%D0%BE%D0%BF%D1%8B%D1%82%D0%B0%20%D0%B8%D0%BB%D0%B8%20%D0%B4%D0%BE%D1%81%D1%82%D0%B0%D1%82%D0%BE%D1%87%D0%BD%D0%BE%20%D0%B7%D0%BD%D0%B0%D1%82%D1%8C%2C%20%D0%BA%D0%BE%D0%B3%D0%B4%D0%B0%20%D0%BD%D0%BE%D0%B3%D0%B0%20%D0%BA%D0%BE%D1%81%D0%BD%D1%83%D0%BB%D0%B0%D1%81%D1%8C%20%D0%B7%D0%B5%D0%BC%D0%BB%D0%B8%20%D0%B8%20%D0%BA%D0%BE%D0%B3%D0%B4%D0%B0%20%D0%BE%D1%82%D0%BE%D1%80%D0%B2%D0%B0%D0%BB%D0%B0%D1%81%D1%8C%3F%0A%0A%D0%9E%D1%82%D0%B2%D0%B5%D1%82%3A%20) · [по почте](mailto:n.i.c.laboratories@gmail.com?subject=NIC-Strelka%3A%20%D0%92%D1%8B%20%D0%B8%D0%B7%D1%83%D1%87%D0%B0%D0%B5%D1%82%D0%B5%20%D0%B4%D0%B2%D0%B8%D0%B6%D0%B5%D0%BD%D0%B8%D0%B5%20%D0%B6%D0%B8%D0%B2%D0%BE%D1%82%D0%BD%D1%8B%D1%85%3F&body=%D0%92%D1%8B%20%D0%B8%D0%B7%D1%83%D1%87%D0%B0%D0%B5%D1%82%D0%B5%20%D0%B4%D0%B2%D0%B8%D0%B6%D0%B5%D0%BD%D0%B8%D0%B5%20%D0%B6%D0%B8%D0%B2%D0%BE%D1%82%D0%BD%D1%8B%D1%85%3F%20%D0%9D%D1%83%D0%B6%D0%BD%D0%B0%20%D0%BB%D0%B8%20%D0%B2%D0%B0%D0%BC%20%D1%81%D0%B8%D0%BB%D0%B0%20%D1%83%D0%B4%D0%B0%D1%80%D0%B0%20%D0%BA%D0%BE%D0%BF%D1%8B%D1%82%D0%B0%20%D0%B8%D0%BB%D0%B8%20%D0%B4%D0%BE%D1%81%D1%82%D0%B0%D1%82%D0%BE%D1%87%D0%BD%D0%BE%20%D0%B7%D0%BD%D0%B0%D1%82%D1%8C%2C%20%D0%BA%D0%BE%D0%B3%D0%B4%D0%B0%20%D0%BD%D0%BE%D0%B3%D0%B0%20%D0%BA%D0%BE%D1%81%D0%BD%D1%83%D0%BB%D0%B0%D1%81%D1%8C%20%D0%B7%D0%B5%D0%BC%D0%BB%D0%B8%20%D0%B8%20%D0%BA%D0%BE%D0%B3%D0%B4%D0%B0%20%D0%BE%D1%82%D0%BE%D1%80%D0%B2%D0%B0%D0%BB%D0%B0%D1%81%D1%8C%3F%0A%0A%D0%9E%D1%82%D0%B2%D0%B5%D1%82%3A%20)

<details>
<summary><b>Другие вопросы</b></summary>

- **Вы оцениваете хромоту?** На глаз или прибором, и что в приборе вас не устраивает?
  → [ответить на GitHub](https://github.com/Project-NIC/NIC-Strelka/issues/new?title=NIC-Strelka%3A%20%D0%92%D1%8B%20%D0%BE%D1%86%D0%B5%D0%BD%D0%B8%D0%B2%D0%B0%D0%B5%D1%82%D0%B5%20%D1%85%D1%80%D0%BE%D0%BC%D0%BE%D1%82%D1%83%3F&body=%D0%92%D1%8B%20%D0%BE%D1%86%D0%B5%D0%BD%D0%B8%D0%B2%D0%B0%D0%B5%D1%82%D0%B5%20%D1%85%D1%80%D0%BE%D0%BC%D0%BE%D1%82%D1%83%3F%20%D0%9D%D0%B0%20%D0%B3%D0%BB%D0%B0%D0%B7%20%D0%B8%D0%BB%D0%B8%20%D0%BF%D1%80%D0%B8%D0%B1%D0%BE%D1%80%D0%BE%D0%BC%2C%20%D0%B8%20%D1%87%D1%82%D0%BE%20%D0%B2%20%D0%BF%D1%80%D0%B8%D0%B1%D0%BE%D1%80%D0%B5%20%D0%B2%D0%B0%D1%81%20%D0%BD%D0%B5%20%D1%83%D1%81%D1%82%D1%80%D0%B0%D0%B8%D0%B2%D0%B0%D0%B5%D1%82%3F%0A%0A%D0%9E%D1%82%D0%B2%D0%B5%D1%82%3A%20) · [по почте](mailto:n.i.c.laboratories@gmail.com?subject=NIC-Strelka%3A%20%D0%92%D1%8B%20%D0%BE%D1%86%D0%B5%D0%BD%D0%B8%D0%B2%D0%B0%D0%B5%D1%82%D0%B5%20%D1%85%D1%80%D0%BE%D0%BC%D0%BE%D1%82%D1%83%3F&body=%D0%92%D1%8B%20%D0%BE%D1%86%D0%B5%D0%BD%D0%B8%D0%B2%D0%B0%D0%B5%D1%82%D0%B5%20%D1%85%D1%80%D0%BE%D0%BC%D0%BE%D1%82%D1%83%3F%20%D0%9D%D0%B0%20%D0%B3%D0%BB%D0%B0%D0%B7%20%D0%B8%D0%BB%D0%B8%20%D0%BF%D1%80%D0%B8%D0%B1%D0%BE%D1%80%D0%BE%D0%BC%2C%20%D0%B8%20%D1%87%D1%82%D0%BE%20%D0%B2%20%D0%BF%D1%80%D0%B8%D0%B1%D0%BE%D1%80%D0%B5%20%D0%B2%D0%B0%D1%81%20%D0%BD%D0%B5%20%D1%83%D1%81%D1%82%D1%80%D0%B0%D0%B8%D0%B2%D0%B0%D0%B5%D1%82%3F%0A%0A%D0%9E%D1%82%D0%B2%D0%B5%D1%82%3A%20)
- **Нашлось бы у вас две минуты на калибровку перед обследованием?** Каждый датчик кладут на шесть
  граней, на каждую по 5 секунд. Стали бы вы это делать и как часто?
  → [ответить на GitHub](https://github.com/Project-NIC/NIC-Strelka/issues/new?title=NIC-Strelka%3A%20%D0%9D%D0%B0%D1%88%D0%BB%D0%BE%D1%81%D1%8C%20%D0%B1%D1%8B%20%D1%83%20%D0%B2%D0%B0%D1%81%20%D0%B4%D0%B2%D0%B5%20%D0%BC%D0%B8%D0%BD%D1%83%D1%82%D1%8B%20%D0%BD%D0%B0%20%D0%BA%D0%B0%D0%BB%D0%B8%D0%B1%D1%80%D0%BE%D0%B2%D0%BA%D1%83%20%D0%BF%D0%B5%D1%80%D0%B5%D0%B4%20%D0%BE%D0%B1%D1%81%D0%BB%D0%B5%D0%B4%D0%BE%D0%B2%D0%B0%D0%BD%D0%B8%D0%B5%D0%BC%3F&body=%D0%9D%D0%B0%D1%88%D0%BB%D0%BE%D1%81%D1%8C%20%D0%B1%D1%8B%20%D1%83%20%D0%B2%D0%B0%D1%81%20%D0%B4%D0%B2%D0%B5%20%D0%BC%D0%B8%D0%BD%D1%83%D1%82%D1%8B%20%D0%BD%D0%B0%20%D0%BA%D0%B0%D0%BB%D0%B8%D0%B1%D1%80%D0%BE%D0%B2%D0%BA%D1%83%20%D0%BF%D0%B5%D1%80%D0%B5%D0%B4%20%D0%BE%D0%B1%D1%81%D0%BB%D0%B5%D0%B4%D0%BE%D0%B2%D0%B0%D0%BD%D0%B8%D0%B5%D0%BC%3F%20%D0%9A%D0%B0%D0%B6%D0%B4%D1%8B%D0%B9%20%D0%B4%D0%B0%D1%82%D1%87%D0%B8%D0%BA%20%D0%BA%D0%BB%D0%B0%D0%B4%D1%83%D1%82%20%D0%BD%D0%B0%20%D1%88%D0%B5%D1%81%D1%82%D1%8C%20%D0%B3%D1%80%D0%B0%D0%BD%D0%B5%D0%B9%2C%20%D0%BD%D0%B0%20%D0%BA%D0%B0%D0%B6%D0%B4%D1%83%D1%8E%20%D0%BF%D0%BE%205%20%D1%81%D0%B5%D0%BA%D1%83%D0%BD%D0%B4.%20%D0%A1%D1%82%D0%B0%D0%BB%D0%B8%20%D0%B1%D1%8B%20%D0%B2%D1%8B%20%D1%8D%D1%82%D0%BE%20%D0%B4%D0%B5%D0%BB%D0%B0%D1%82%D1%8C%20%D0%B8%20%D0%BA%D0%B0%D0%BA%20%D1%87%D0%B0%D1%81%D1%82%D0%BE%3F%0A%0A%D0%9E%D1%82%D0%B2%D0%B5%D1%82%3A%20) · [по почте](mailto:n.i.c.laboratories@gmail.com?subject=NIC-Strelka%3A%20%D0%9D%D0%B0%D1%88%D0%BB%D0%BE%D1%81%D1%8C%20%D0%B1%D1%8B%20%D1%83%20%D0%B2%D0%B0%D1%81%20%D0%B4%D0%B2%D0%B5%20%D0%BC%D0%B8%D0%BD%D1%83%D1%82%D1%8B%20%D0%BD%D0%B0%20%D0%BA%D0%B0%D0%BB%D0%B8%D0%B1%D1%80%D0%BE%D0%B2%D0%BA%D1%83%20%D0%BF%D0%B5%D1%80%D0%B5%D0%B4%20%D0%BE%D0%B1%D1%81%D0%BB%D0%B5%D0%B4%D0%BE%D0%B2%D0%B0%D0%BD%D0%B8%D0%B5%D0%BC%3F&body=%D0%9D%D0%B0%D1%88%D0%BB%D0%BE%D1%81%D1%8C%20%D0%B1%D1%8B%20%D1%83%20%D0%B2%D0%B0%D1%81%20%D0%B4%D0%B2%D0%B5%20%D0%BC%D0%B8%D0%BD%D1%83%D1%82%D1%8B%20%D0%BD%D0%B0%20%D0%BA%D0%B0%D0%BB%D0%B8%D0%B1%D1%80%D0%BE%D0%B2%D0%BA%D1%83%20%D0%BF%D0%B5%D1%80%D0%B5%D0%B4%20%D0%BE%D0%B1%D1%81%D0%BB%D0%B5%D0%B4%D0%BE%D0%B2%D0%B0%D0%BD%D0%B8%D0%B5%D0%BC%3F%20%D0%9A%D0%B0%D0%B6%D0%B4%D1%8B%D0%B9%20%D0%B4%D0%B0%D1%82%D1%87%D0%B8%D0%BA%20%D0%BA%D0%BB%D0%B0%D0%B4%D1%83%D1%82%20%D0%BD%D0%B0%20%D1%88%D0%B5%D1%81%D1%82%D1%8C%20%D0%B3%D1%80%D0%B0%D0%BD%D0%B5%D0%B9%2C%20%D0%BD%D0%B0%20%D0%BA%D0%B0%D0%B6%D0%B4%D1%83%D1%8E%20%D0%BF%D0%BE%205%20%D1%81%D0%B5%D0%BA%D1%83%D0%BD%D0%B4.%20%D0%A1%D1%82%D0%B0%D0%BB%D0%B8%20%D0%B1%D1%8B%20%D0%B2%D1%8B%20%D1%8D%D1%82%D0%BE%20%D0%B4%D0%B5%D0%BB%D0%B0%D1%82%D1%8C%20%D0%B8%20%D0%BA%D0%B0%D0%BA%20%D1%87%D0%B0%D1%81%D1%82%D0%BE%3F%0A%0A%D0%9E%D1%82%D0%B2%D0%B5%D1%82%3A%20)
- **Вы заряжаете в клинике набор приборов?** Сколько сразу и что вас при этом задерживает?
  → [ответить на GitHub](https://github.com/Project-NIC/NIC-Strelka/issues/new?title=NIC-Strelka%3A%20%D0%92%D1%8B%20%D0%B7%D0%B0%D1%80%D1%8F%D0%B6%D0%B0%D0%B5%D1%82%D0%B5%20%D0%B2%20%D0%BA%D0%BB%D0%B8%D0%BD%D0%B8%D0%BA%D0%B5%20%D0%BD%D0%B0%D0%B1%D0%BE%D1%80%20%D0%BF%D1%80%D0%B8%D0%B1%D0%BE%D1%80%D0%BE%D0%B2%3F&body=%D0%92%D1%8B%20%D0%B7%D0%B0%D1%80%D1%8F%D0%B6%D0%B0%D0%B5%D1%82%D0%B5%20%D0%B2%20%D0%BA%D0%BB%D0%B8%D0%BD%D0%B8%D0%BA%D0%B5%20%D0%BD%D0%B0%D0%B1%D0%BE%D1%80%20%D0%BF%D1%80%D0%B8%D0%B1%D0%BE%D1%80%D0%BE%D0%B2%3F%20%D0%A1%D0%BA%D0%BE%D0%BB%D1%8C%D0%BA%D0%BE%20%D1%81%D1%80%D0%B0%D0%B7%D1%83%20%D0%B8%20%D1%87%D1%82%D0%BE%20%D0%B2%D0%B0%D1%81%20%D0%BF%D1%80%D0%B8%20%D1%8D%D1%82%D0%BE%D0%BC%20%D0%B7%D0%B0%D0%B4%D0%B5%D1%80%D0%B6%D0%B8%D0%B2%D0%B0%D0%B5%D1%82%3F%0A%0A%D0%9E%D1%82%D0%B2%D0%B5%D1%82%3A%20) · [по почте](mailto:n.i.c.laboratories@gmail.com?subject=NIC-Strelka%3A%20%D0%92%D1%8B%20%D0%B7%D0%B0%D1%80%D1%8F%D0%B6%D0%B0%D0%B5%D1%82%D0%B5%20%D0%B2%20%D0%BA%D0%BB%D0%B8%D0%BD%D0%B8%D0%BA%D0%B5%20%D0%BD%D0%B0%D0%B1%D0%BE%D1%80%20%D0%BF%D1%80%D0%B8%D0%B1%D0%BE%D1%80%D0%BE%D0%B2%3F&body=%D0%92%D1%8B%20%D0%B7%D0%B0%D1%80%D1%8F%D0%B6%D0%B0%D0%B5%D1%82%D0%B5%20%D0%B2%20%D0%BA%D0%BB%D0%B8%D0%BD%D0%B8%D0%BA%D0%B5%20%D0%BD%D0%B0%D0%B1%D0%BE%D1%80%20%D0%BF%D1%80%D0%B8%D0%B1%D0%BE%D1%80%D0%BE%D0%B2%3F%20%D0%A1%D0%BA%D0%BE%D0%BB%D1%8C%D0%BA%D0%BE%20%D1%81%D1%80%D0%B0%D0%B7%D1%83%20%D0%B8%20%D1%87%D1%82%D0%BE%20%D0%B2%D0%B0%D1%81%20%D0%BF%D1%80%D0%B8%20%D1%8D%D1%82%D0%BE%D0%BC%20%D0%B7%D0%B0%D0%B4%D0%B5%D1%80%D0%B6%D0%B8%D0%B2%D0%B0%D0%B5%D1%82%3F%0A%0A%D0%9E%D1%82%D0%B2%D0%B5%D1%82%3A%20)
- **Вы работаете в лаборатории с Visual3D, QTM или Nexus?** Откроет ли ваша программа файл C3D
  только с аналоговыми каналами, без маркеров?
  → [ответить на GitHub](https://github.com/Project-NIC/NIC-Strelka/issues/new?title=NIC-Strelka%3A%20%D0%92%D1%8B%20%D1%80%D0%B0%D0%B1%D0%BE%D1%82%D0%B0%D0%B5%D1%82%D0%B5%20%D0%B2%20%D0%BB%D0%B0%D0%B1%D0%BE%D1%80%D0%B0%D1%82%D0%BE%D1%80%D0%B8%D0%B8%20%D1%81%20Visual3D%2C%20QTM%20%D0%B8%D0%BB%D0%B8%20Nexus%3F&body=%D0%92%D1%8B%20%D1%80%D0%B0%D0%B1%D0%BE%D1%82%D0%B0%D0%B5%D1%82%D0%B5%20%D0%B2%20%D0%BB%D0%B0%D0%B1%D0%BE%D1%80%D0%B0%D1%82%D0%BE%D1%80%D0%B8%D0%B8%20%D1%81%20Visual3D%2C%20QTM%20%D0%B8%D0%BB%D0%B8%20Nexus%3F%20%D0%9E%D1%82%D0%BA%D1%80%D0%BE%D0%B5%D1%82%20%D0%BB%D0%B8%20%D0%B2%D0%B0%D1%88%D0%B0%20%D0%BF%D1%80%D0%BE%D0%B3%D1%80%D0%B0%D0%BC%D0%BC%D0%B0%20%D1%84%D0%B0%D0%B9%D0%BB%20C3D%20%D1%82%D0%BE%D0%BB%D1%8C%D0%BA%D0%BE%20%D1%81%20%D0%B0%D0%BD%D0%B0%D0%BB%D0%BE%D0%B3%D0%BE%D0%B2%D1%8B%D0%BC%D0%B8%20%D0%BA%D0%B0%D0%BD%D0%B0%D0%BB%D0%B0%D0%BC%D0%B8%2C%20%D0%B1%D0%B5%D0%B7%20%D0%BC%D0%B0%D1%80%D0%BA%D0%B5%D1%80%D0%BE%D0%B2%3F%0A%0A%D0%9E%D1%82%D0%B2%D0%B5%D1%82%3A%20) · [по почте](mailto:n.i.c.laboratories@gmail.com?subject=NIC-Strelka%3A%20%D0%92%D1%8B%20%D1%80%D0%B0%D0%B1%D0%BE%D1%82%D0%B0%D0%B5%D1%82%D0%B5%20%D0%B2%20%D0%BB%D0%B0%D0%B1%D0%BE%D1%80%D0%B0%D1%82%D0%BE%D1%80%D0%B8%D0%B8%20%D1%81%20Visual3D%2C%20QTM%20%D0%B8%D0%BB%D0%B8%20Nexus%3F&body=%D0%92%D1%8B%20%D1%80%D0%B0%D0%B1%D0%BE%D1%82%D0%B0%D0%B5%D1%82%D0%B5%20%D0%B2%20%D0%BB%D0%B0%D0%B1%D0%BE%D1%80%D0%B0%D1%82%D0%BE%D1%80%D0%B8%D0%B8%20%D1%81%20Visual3D%2C%20QTM%20%D0%B8%D0%BB%D0%B8%20Nexus%3F%20%D0%9E%D1%82%D0%BA%D1%80%D0%BE%D0%B5%D1%82%20%D0%BB%D0%B8%20%D0%B2%D0%B0%D1%88%D0%B0%20%D0%BF%D1%80%D0%BE%D0%B3%D1%80%D0%B0%D0%BC%D0%BC%D0%B0%20%D1%84%D0%B0%D0%B9%D0%BB%20C3D%20%D1%82%D0%BE%D0%BB%D1%8C%D0%BA%D0%BE%20%D1%81%20%D0%B0%D0%BD%D0%B0%D0%BB%D0%BE%D0%B3%D0%BE%D0%B2%D1%8B%D0%BC%D0%B8%20%D0%BA%D0%B0%D0%BD%D0%B0%D0%BB%D0%B0%D0%BC%D0%B8%2C%20%D0%B1%D0%B5%D0%B7%20%D0%BC%D0%B0%D1%80%D0%BA%D0%B5%D1%80%D0%BE%D0%B2%3F%0A%0A%D0%9E%D1%82%D0%B2%D0%B5%D1%82%3A%20)
- **Вы куёте лошадей или ставите им пластиковые подковы?** Где в подкове уцелел бы маленький
  датчик?
  → [ответить на GitHub](https://github.com/Project-NIC/NIC-Strelka/issues/new?title=NIC-Strelka%3A%20%D0%92%D1%8B%20%D0%BA%D1%83%D1%91%D1%82%D0%B5%20%D0%BB%D0%BE%D1%88%D0%B0%D0%B4%D0%B5%D0%B9%20%D0%B8%D0%BB%D0%B8%20%D1%81%D1%82%D0%B0%D0%B2%D0%B8%D1%82%D0%B5%20%D0%B8%D0%BC%20%D0%BF%D0%BB%D0%B0%D1%81%D1%82%D0%B8%D0%BA%D0%BE%D0%B2%D1%8B%D0%B5%20%D0%BF%D0%BE%D0%B4%D0%BA%D0%BE%D0%B2%D1%8B%3F&body=%D0%92%D1%8B%20%D0%BA%D1%83%D1%91%D1%82%D0%B5%20%D0%BB%D0%BE%D1%88%D0%B0%D0%B4%D0%B5%D0%B9%20%D0%B8%D0%BB%D0%B8%20%D1%81%D1%82%D0%B0%D0%B2%D0%B8%D1%82%D0%B5%20%D0%B8%D0%BC%20%D0%BF%D0%BB%D0%B0%D1%81%D1%82%D0%B8%D0%BA%D0%BE%D0%B2%D1%8B%D0%B5%20%D0%BF%D0%BE%D0%B4%D0%BA%D0%BE%D0%B2%D1%8B%3F%20%D0%93%D0%B4%D0%B5%20%D0%B2%20%D0%BF%D0%BE%D0%B4%D0%BA%D0%BE%D0%B2%D0%B5%20%D1%83%D1%86%D0%B5%D0%BB%D0%B5%D0%BB%20%D0%B1%D1%8B%20%D0%BC%D0%B0%D0%BB%D0%B5%D0%BD%D1%8C%D0%BA%D0%B8%D0%B9%20%D0%B4%D0%B0%D1%82%D1%87%D0%B8%D0%BA%3F%0A%0A%D0%9E%D1%82%D0%B2%D0%B5%D1%82%3A%20) · [по почте](mailto:n.i.c.laboratories@gmail.com?subject=NIC-Strelka%3A%20%D0%92%D1%8B%20%D0%BA%D1%83%D1%91%D1%82%D0%B5%20%D0%BB%D0%BE%D1%88%D0%B0%D0%B4%D0%B5%D0%B9%20%D0%B8%D0%BB%D0%B8%20%D1%81%D1%82%D0%B0%D0%B2%D0%B8%D1%82%D0%B5%20%D0%B8%D0%BC%20%D0%BF%D0%BB%D0%B0%D1%81%D1%82%D0%B8%D0%BA%D0%BE%D0%B2%D1%8B%D0%B5%20%D0%BF%D0%BE%D0%B4%D0%BA%D0%BE%D0%B2%D1%8B%3F&body=%D0%92%D1%8B%20%D0%BA%D1%83%D1%91%D1%82%D0%B5%20%D0%BB%D0%BE%D1%88%D0%B0%D0%B4%D0%B5%D0%B9%20%D0%B8%D0%BB%D0%B8%20%D1%81%D1%82%D0%B0%D0%B2%D0%B8%D1%82%D0%B5%20%D0%B8%D0%BC%20%D0%BF%D0%BB%D0%B0%D1%81%D1%82%D0%B8%D0%BA%D0%BE%D0%B2%D1%8B%D0%B5%20%D0%BF%D0%BE%D0%B4%D0%BA%D0%BE%D0%B2%D1%8B%3F%20%D0%93%D0%B4%D0%B5%20%D0%B2%20%D0%BF%D0%BE%D0%B4%D0%BA%D0%BE%D0%B2%D0%B5%20%D1%83%D1%86%D0%B5%D0%BB%D0%B5%D0%BB%20%D0%B1%D1%8B%20%D0%BC%D0%B0%D0%BB%D0%B5%D0%BD%D1%8C%D0%BA%D0%B8%D0%B9%20%D0%B4%D0%B0%D1%82%D1%87%D0%B8%D0%BA%3F%0A%0A%D0%9E%D1%82%D0%B2%D0%B5%D1%82%3A%20)

</details>

## Части

| часть | что это |
|---|---|
| <img src="pictures/belka.jpg" width="90"/><br/>[**Belka**](PARTS.md) | блок, закреплённый на животном, со своим датчиком и своей картой, на своей основной плате, [Materinka](BOARD.md), ядро которой общее для всех блоков. |
| <img src="pictures/zvjozdocka.jpg" width="90"/><br/>[**Zvjozdočka**](PARTS.md) | Belka для промышленности, с сырыми данными ICM-42686-P до 32 кГц: для машин в цехе, отдельный набор со своим Povodok |
| <img src="pictures/ugoljok.jpg" width="90"/><br/>[**Ugoljok**](PARTS.md) | концепт: Belka для сильных ударов на копыте, с LSM6DSV320X до ±320 g в более прочной коробке; описан, но не делается, кому он нужен, тот его соберёт. Обследования ударов пока выполняет Kryska с тем же датчиком |
| <img src="pictures/povodok.jpg" width="90"/><br/>[**Povodok**](BOARD.md#povodok) | командир набора, от одного до четырёх в наборе ради дальности: шлёт время, собирает то, что просит телефон, и передаёт это дальше, по USB или Wi-Fi; своя Materinka с модулем Wi-Fi, без датчика и карты — его плата в [`BOARD.md`](BOARD.md#povodok), прошивка в [`FIRMWARE.md`](FIRMWARE.md), связь с телефоном в [`PHONE.md`](PHONE.md) |
| <img src="pictures/materinka.jpg" width="90"/><br/>[**Materinka**](BOARD.md) | базовая плата, на которой построен каждый блок: одно ядро, нарисованное одинаково, у каждого блока своя |
| <img src="pictures/kryska.jpg" width="90"/><br/>[**Kryska**](kryska/README.md) | маленькая Belka, для мелких животных и обычных обследований: память на своей плате, прочная уже в базовом исполнении |
| <img src="pictures/pusinka.jpg" width="90"/><br/>[**Pušinka**](APP.md) | приложение на телефоне ветеринара или на компьютере; его основа в [`app/`](app/) |
| <img src="pictures/stykovka.jpg" width="90"/><br/>[**Stykovka**](PARTS.md#the-inlet) | часть оборудования: пятиконтактный магнитный разъём, Promax NC2347-05B на кабеле против NF2347-05B в крышке блока, на кабеле или на станции для всего набора с USB-хабом, пока не спроектированной. Служит только для зарядки и USB к компьютеру, который копирует все блоки разом |
| <img src="pictures/korabl.jpg" width="90"/><br/>[**Korabl**](koroljov/README.md) | коробка блока, у каждого своего размера: герметичный корпус, его окошко для света, его крепление |
| <img src="pictures/semjorka.jpg" width="90"/><br/>[**Semjorka**](koroljov/README.md) | кейс, в котором едет весь набор |
| <img src="pictures/koroljov.jpg" width="90"/><br/>[**Koroljov**](koroljov/README.md) | строитель: блок и набор как конструкция — коробки Korabl, блок на теле, Stykovka и Semjorka |

Почему собаки и что значат имена — на странице [«Имена»](NAMES.md) (по-английски).

**Экраны Pušinka в эскизах** — замысел, не готовый вид; все они в
[`APP.md`](APP.md), *The menus* (по-английски):

<table align="center"><tr>
<td align="center"><img src="app/mockups/en/measurement-a-choice.png" width="290"/><br/>
измерение: выбор устройств</td>
<td align="center"><img src="app/mockups/en/measurement-c-curves.png" width="290"/><br/>
кривые живого просмотра</td>
<td align="center"><img src="app/mockups/en/data-b-download.png" width="290"/><br/>
загрузка в один C3D</td>
</tr></table>

## Как это работает

```
  Pušinka, на телефоне или компьютере
        │  USB на магнитном разъёме или Wi-Fi на 5 ГГц:
        │  Povodok — клиент точки доступа телефона, ноутбука или сети здания
  Povodok 1 … 4, поводки — командует первый
        │  собственное радио Strelka на 2,4 ГГц: SYNC каждого Povodok в своём слоте;
        │  Belka передаёт в своём слоте, между SYNC — по своим часам
  ┌─────┼──────┬────────┐
Belka Belka  Belka …  Belka       каждая слышит любой Povodok; никто ничего не пересылает
                                  (до 32 блоков в наборе)
```

- **Одно время для всего набора.** Каждый Povodok шлёт свой SYNC каждые 20 мс; каждая Belka
  подстраивает часы своего датчика по одному такту, пока её отсчёты не лягут на сетку набора, так
  что все блоки берут отсчёты в одни и те же мгновения, с точностью до микросекунд.
- **Запись целиком в каждой Belka**, на её собственной карте microSD, в собственном формате Strelka,
  описанном до байта ([`RECORD.md`](RECORD.md)), с конвертерами в C3D и CSV; то, что пропустит
  радио, остаётся на карте. Belka не вычисляет ничего, кроме своего поворота для живого просмотра и
  своей калибровки по шести граням: любой анализ — дело приложения или компьютера.
- **Живой просмотр** 50 или 100 Гц на блок, в кватернионах или сырыми отсчётами: его собирает
  первый Povodok и передаёт дальше по кабелю USB или по Wi-Fi, или каждый Povodok в одной сети
  Wi-Fi шлёт то, что слышит ([`PRINCIPLE.md`](PRINCIPLE.md)).
- **Замок.** Пароль приложения проверяется вызовом и ответом и никогда не идёт по кабелю или по
  воздуху; каждый пакет между Povodok и Belka и каждый SYNC подписан ключом набора; прошивка
  запускается, только если подписана производителем.
- **Выгрузка** по радио; или каждая Belka на своём кабеле как диск, в наборе только для чтения;
  или весь набор в Stykovka с USB-хабом, компьютер копирует все диски разом.
- **Без кнопок:** два магнита, A и B, и двухцветный свет — включение, выключение, состояние
  аккумулятора, заводские настройки; измерение запускает и останавливает приложение
  ([`FIRMWARE.md`](FIRMWARE.md), *The magnets and the light*).

Плата и детали — в [`BOARD.md`](BOARD.md) и [`PARTS.md`](PARTS.md), прошивка — в
[`FIRMWARE.md`](FIRMWARE.md), сторона приложения до байта — в [`PHONE.md`](PHONE.md) и
[`COMMANDS.md`](COMMANDS.md) (по-английски).

## Что существует

<details>
<summary>Системы, которые измеряют движущееся животное инерциальными датчиками на его теле:
дешёвые наборы, для лошади, для собаки, для коровы</summary>

- **Дешёвые наборы — то, что Strelka заменяет.** Беспроводные блоки с MPU-9250, которые продают по
  четыре в наборе, вроде WitMotion WT901BLECL: Bluetooth LE 5.0, выход до 200 Гц, около 48 $ за блок
  ([RobotShop](https://www.robotshop.com/products/witmotion-witmotion-wt901blecl-mpu9250-high-precision-9-axis-gyroscope-accelerometer-magnetometer-3-axis-bluetooth-ahrs-imu-sensor-arduino)),
  не больше четырёх одновременно
  ([Desertcart](https://desertcart.lk/products/511015272-bluetooth-5-0-accelerometer-inclinometer-wt-9011-dcl-mpu-9250-high-precision-9-axis-gyroscope-angle-xy-0-2-accuracy-magnetometer-with-kalman-filter-low-power-3-axis-ahrs-imu-sensor-for-arduino)).
- **Лошадь.** Equinosis Lameness Locator, который продают ветеринарам: датчики на голове, тазу и
  правой передней ноге, данные идут потоком на планшет, пока лошадь бежит рысью ([University of
  Adelaide](https://www.adelaide.edu.au/vet/ua/media/528/Client-Brochure_2019-web.pdf), [Horse
  Sport](https://horsesport.com/magazine/business/pinpointing-lameness-with-technology/)).
  EquiMoves, исследовательская система: до восьми синхронизированных датчиков на затылке, холке,
  крестце, грудине и каждой ноге ([Bosch et al., *Sensors*
  2018](https://doi.org/10.3390/s18030850)).
- **Собака.** Системы, продаваемой для собак, не найдено. Lameness Locator с изменённой программой
  опробовали на собаках, бегущих рысью ([Stenman, SLU 2019](https://stud.epsilon.slu.se/14611/));
  GaitKeeper — исследовательская система
  ([PMC5335924](https://www.ncbi.nlm.nih.gov/pmc/articles/PMC5335924/)).
- **Корова.** Только исследования: акселерометры на задних ногах на четырёх фермах ([*Animal*
  2015](https://resolve.cambridge.org/core/journals/animal/article/abs/lameness-detection-via-legmounted-accelerometers-on-dairy-cows-on-four-commercial-farms/2B43F96D169CE6C73F559435AE828915)),
  девять датчиков на теле коров с вызванной хромотой передней ноги ([Leclercq et al., *Animal*
  2025](https://pub.epsilon.slu.se/id/document/20449105)).

</details>

**Как мы узнаем, что это работает:** на том же животном в то же время Strelka показывает то же,
что система, которую продают ветеринарам. Для лошади это такая система; для собаки и коровы, для
которых такой не продают, — исследовательская система или изменения, о которых сообщают
опубликованные по ней исследования.

## Что она должна уметь

От 1 до 32 блоков на любом животном, около 100 Гц в память и до нескольких кГц, живая картина на 50
или 100 Гц, одно время с точностью до микросекунд, не меньше 15 мин на одной зарядке — каждое
требование с его диапазоном в [`REQUIREMENTS.md`](REQUIREMENTS.md).

## Где что найти

Страницы на английском.

| страница | что |
|---|---|
| **Начать здесь** | |
| [`STATUS.md`](STATUS.md) | что закрыто, что открыто, что скажет только собранный блок |
| [`COMPATIBILITY.md`](COMPATIBILITY.md) | что работает на какой системе, с какой версии и почему не на других |
| [`REQUIREMENTS.md`](REQUIREMENTS.md) | что должен уметь набор, в диапазонах |
| [`NAMES.md`](NAMES.md) | собаки и что значат имена; каждая часть нарисована |
| **Для ветеринара и пользователя** | |
| [`APP.md`](APP.md) | что умеет Pušinka, приложение: шесть меню, калибровка, живой просмотр |
| [`app/mockups/`](app/mockups/) | экраны Pušinka в набросках, рисунок на экран |
| [`ANALYSIS.md`](ANALYSIS.md) | меры хромоты, первый каркас по опубликованным методам |
| [`RECORD.md`](RECORD.md) | что Belka пишет на карту, до байта, с таблицей набора |
| **Железо** | |
| [`PARTS.md`](PARTS.md) | детали, каждая с требованием, которому отвечает |
| [`BOARD.md`](BOARD.md) | Materinka, базовые платы трёх блоков — схема как связи, номиналы, перечень деталей |
| [`kryska/`](kryska/README.md) | Kryska, маленькая Belka, для мелких животных |
| [`koroljov/`](koroljov/README.md) | Koroljov, строитель: коробки Korabl, блок на теле, Stykovka и Semjorka |
| [`board/`](board/) | детали и связи списком и как netlist для EasyEDA; блок-схемы; скрипты, которые их рисуют |
| [`REGULATIONS.md`](REGULATIONS.md) | правила радиосвязи Чешской Республики и ЕС, в цитатах из их текстов |
| **Прошивка и радио** | |
| [`PRINCIPLE.md`](PRINCIPLE.md) | как это работает: правила набора, радио, физика каждого блока и грубый расчёт |
| [`FIRMWARE.md`](FIRMWARE.md) | что делает прошивка Belka и Povodok, каждая сама |
| [`firmware/`](firmware/) | проекты nRF Connect SDK трёх блоков, программа FLPR и их общий код, проверенный на хосте |
| [`COMMANDS.md`](COMMANDS.md) | что говорят друг другу приложение, Povodok и Belka по SMP, до байта |
| [`PHONE.md`](PHONE.md) | что говорят первый Povodok и телефон, до байта |
| **Программы и инструменты** | |
| [`app/`](app/) | основа приложения на Flutter: протокол на Dart и шесть меню Pušinka |
| [`tools/`](tools/) | инструменты записи, в CSV и C3D; тесты прошивки; Černuška, симулированный Povodok; файл набора; образы прошивки для приложения |
| [`analysis/`](analysis/) | код мер хромоты и его проверки на синтетической рыси |
| [`calc/`](calc/) | скрипты за каждой цифрой, их входные данные с источниками в `params.py` и `check.py` |
| **За кулисами** | |
| [`WHY.md`](WHY.md) | что было рассмотрено и отложено, и почему |
| [`CONTRIBUTING.md`](CONTRIBUTING.md) | как изменение попадает внутрь: форма страниц, проверки, что помогает больше всего |

## Что открыто

Что закрыто, что открыто и что скажет только собранный блок — в [`STATUS.md`](STATUS.md).
Нарисованные платы придут после версии 0.9.

Программы — под лицензией MIT, см. [LICENSE](LICENSE); проект аппаратуры, страницы и рисунки — под
CERN-OHL-P v2, см. [LICENSE-HW](LICENSE-HW).

## Благодарности

ИИ-ассистенту Claude (Anthropic) — за большую помощь в работе над этим проектом.

Vive la résistance ! ✊
