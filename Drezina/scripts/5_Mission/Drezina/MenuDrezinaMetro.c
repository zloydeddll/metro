// The «Metro» button of the VPPAdminTools panel (the way VPP's Example.c shows). The button needs the VPP
// permission MenuDrezinaMetro; deleting a line needs Drezina:Admin (checked by the server).
modded class VPPAdminHud
{
	override void DefineButtons()
	{
		super.DefineButtons();
		Print("[Drezina] VPP button Metro defined");
		InsertButton("MenuDrezinaMetro", "Metro", "Drezina/data/textures/drezina_vpp_icon_ca.paa", "Метро Drezina: линии на карте, их входы и пересечения, удаление линии");
	}
};

// The metro lines (the data every client gets from the server, DrezinaMetroMap): the list of lines, the points
// of the selected one (start, crossings in order, end) and a map with every line in its own colour.
class MenuDrezinaMetro extends AdminHudSubMenu
{
	protected static const string DIR = "Drezina/gui/layouts/";
	protected static const string TEX = "\\Drezina\\data\\textures\\";

	protected bool m_Init;
	protected Widget m_Content;
	protected MapWidget m_Map;
	protected TextListboxWidget m_LineList;
	protected TextListboxWidget m_PointList;
	protected TextWidget m_Info;
	protected TextWidget m_Status;
	protected Widget m_BtnLine;
	protected Widget m_BtnAll;
	protected Widget m_BtnReload;
	protected Widget m_BtnDelete;

	protected ref array<ref DrezinaMetroLine> m_Lines = new array<ref DrezinaMetroLine>();
	protected ref array<ref DrezinaMetroCross> m_Cross = new array<ref DrezinaMetroCross>();
	protected ref array<vector> m_PointPos = new array<vector>();
	protected ref array<string> m_PointName = new array<string>();
	protected int m_Ver = -1;
	protected int m_Sel = -1;            // index in m_Lines
	protected int m_LastRow = -2;
	protected int m_LastPoint = -2;
	protected bool m_HasFocus;
	protected vector m_Focus;
	protected string m_FocusName;
	protected int m_DelArm;              // line waiting for the second press
	// building: buttons that send an admin command ("/metro a" ...); {x} in the command = the value of a field
	protected ref array<Widget> m_CmdButtons = new array<Widget>();
	protected ref array<string> m_CmdTexts = new array<string>();
	protected EditBoxWidget m_EdMetroAuto;
	protected EditBoxWidget m_EdDepth;
	protected EditBoxWidget m_EdTp;
	protected EditBoxWidget m_EdRailAuto;
	protected EditBoxWidget m_EdRailId;
	protected int m_MsgVer;
	protected float m_Redraw;

	override void OnCreate(Widget RootW)
	{
		super.OnCreate(RootW);
		M_SUB_WIDGET = CreateWidgets(DIR + "drezinavpp_window.layout");
		M_SUB_WIDGET.SetHandler(this);
		m_TitlePanel = M_SUB_WIDGET.FindAnyWidget("Header");
		m_closeButton = ButtonWidget.Cast(M_SUB_WIDGET.FindAnyWidget("BtnClose"));
		m_Content = M_SUB_WIDGET.FindAnyWidget("Content");

		// left: lines and their points
		MkLabel("Линии метро", 0.0, 0.0, 0.3, 0.04);
		m_LineList = MkList(0.0, 0.045, 0.3, 0.36);
		m_Info = MkLabel("", 0.0, 0.415, 0.3, 0.045);
		MkLabel("Точки линии (клик — на карте)", 0.0, 0.465, 0.3, 0.04);
		m_PointList = MkList(0.0, 0.51, 0.3, 0.3);
		m_BtnLine = MkButton("Вся линия", 0.0, 0.83, 0.147, 0.055);
		m_BtnAll = MkButton("Всё метро", 0.153, 0.83, 0.147, 0.055);
		m_BtnReload = MkButton("Обновить", 0.0, 0.895, 0.147, 0.055);
		m_BtnDelete = MkButton("Удалить линию", 0.153, 0.895, 0.147, 0.055);

		// middle: the map
		Box(0.31, 0.0, 0.32, 0.93);
		m_Map = MapWidget.Cast(Make("drezinavpp_map.layout", 0.31, 0.0, 0.32, 0.93));
		if (m_Map)
		{
			PlayerBase me = PlayerBase.Cast(GetGame().GetPlayer());
			m_Map.SetScale(0.5);
			if (me)
				m_Map.SetMapPos(me.GetPosition());
		}
		m_Status = MkLabel("", 0.31, 0.935, 0.69, 0.06);
		if (m_Status)
			m_Status.SetColor(ARGB(255, 233, 163, 61));

		// right: building (the commands of the chat; the points are put where you stand)
		float x0 = 0.645;
		float bw = 0.175;
		float x1 = x0 + bw + 0.005;
		float h = 0.046;
		float fw = 0.07;
		MkLabel("НОВАЯ ЛИНИЯ МЕТРО (точки ставятся там, где вы стоите)", x0, 0.0, 0.355, 0.04);
		CmdButton("Вход A здесь", "/metro a", x0, 0.045, bw, h);
		CmdButton("Выход B здесь", "/metro b", x1, 0.045, bw, h);
		CmdButton("Поворот здесь", "/metro via", x0, 0.097, bw, h);
		CmdButton("Убрать точку", "/metro undo", x1, 0.097, bw, h);
		m_EdMetroAuto = MkEdit(x0, 0.149, fw, h);
		SetEdit(m_EdMetroAuto, "25");
		CmdButton("Повороты сами, м", "/metro auto {metroauto}", x0 + fw + 0.005, 0.149, bw - fw - 0.005, h);
		CmdButton("Стоп авто", "/metro auto 0", x1, 0.149, bw, h);
		CmdButton("Черновик: инфо", "/metro info", x0, 0.201, bw, h);
		CmdButton("Список линий", "/metro list", x1, 0.201, bw, h);
		MkLabel("Глубина, м (пусто = обычная)", x0, 0.253, bw + 0.05, h);
		m_EdDepth = MkEdit(x1 + 0.05, 0.253, bw - 0.05, h);
		float tw = 0.115;
		CmdButton("Построить под землёй", "/metro build {depth}", x0, 0.305, 3 * tw + 0.01, h);
		CmdButton("Пересоздать объекты", "/metro rebuild", x0, 0.357, bw, h);
		CmdButton("Маршрут Чернарусь", "/metro preset", x1, 0.357, bw, h);
		m_EdTp = MkEdit(x0, 0.409, bw, h);
		SetEdit(m_EdTp, "a");
		CmdButton("Телепорт (a, b, номер, x z)", "/metro tp {tp}", x1, 0.409, bw, h);

		MkLabel("РЕЛЬСЫ НА ПОВЕРХНОСТИ", x0, 0.49, 0.355, 0.04);
		CmdButton("Новый путь здесь", "/rail new", x0, 0.535, bw, h);
		CmdButton("Точка здесь", "/rail add", x1, 0.535, bw, h);
		CmdButton("Убрать точку", "/rail undo", x0, 0.587, bw, h);
		CmdButton("Готово (сохранить)", "/rail done", x1, 0.587, bw, h);
		CmdButton("Отменить черновик", "/rail cancel", x0, 0.639, bw, h);
		CmdButton("Продлить ближайший", "/rail extend", x1, 0.639, bw, h);
		m_EdRailAuto = MkEdit(x0, 0.691, fw, h);
		SetEdit(m_EdRailAuto, "15");
		CmdButton("Точки сами, м", "/rail auto {railauto}", x0 + fw + 0.005, 0.691, bw - fw - 0.005, h);
		CmdButton("Стоп авто", "/rail auto 0", x1, 0.691, bw, h);
		CmdButton("Выдать дрезину", "/rail take", x0, 0.743, bw, h);
		CmdButton("Список путей", "/rail list", x1, 0.743, bw, h);
		m_EdRailId = MkEdit(x0, 0.795, fw, h);
		CmdButton("Удалить путь (пусто = ближ.)", "/rail del {railid}", x0 + fw + 0.005, 0.795, bw * 2 - fw, h);
		CmdButton("Телепорт к пути №", "/rail tp {railid}", x0, 0.847, bw, h);
		CmdButton("Перечитать настройки", "/rail reload", x1, 0.847, bw, h);

		Load();
		m_Init = true;
	}

	// ---------------------------------------------------------------- widget helpers

	// a thin rim behind a map: ONE panel a little bigger than the block (the engine caps how many widgets all
	// mods together may create, a 5-widget frame per block ate that up)
	protected void Box(float x, float y, float w, float h)
	{
		if (!m_Content)
			return;
		Widget b = GetGame().GetWorkspace().CreateWidgets(DIR + "drezinavpp_box.layout", m_Content);
		if (!b)
			return;
		b.SetPos(x - 0.002, y - 0.003);
		b.SetSize(w + 0.004, h + 0.006);
	}

	protected Widget Make(string file, float x, float y, float w, float h)
	{
		Widget wd = GetGame().GetWorkspace().CreateWidgets(DIR + file, m_Content);
		if (!wd)
			return null;
		wd.SetPos(x, y);
		wd.SetSize(w, h);
		return wd;
	}

	protected TextWidget MkLabel(string text, float x, float y, float w, float h)
	{
		TextWidget t = TextWidget.Cast(Make("drezinavpp_label.layout", x, y, w, h));
		if (t)
			t.SetText(text);
		return t;
	}

	// the text of a button is a separate label on top of it: text inside the button did not show in this window
	protected ref array<Widget> m_LabelButtons = new array<Widget>();
	protected ref array<Widget> m_ButtonLabels = new array<Widget>();

	// kept as Widget: in this window ButtonWidget.Cast of the created button came back null (the buttons showed,
	// but nothing was set on them), so nothing here depends on that cast
	protected Widget MkButton(string text, float x, float y, float w, float h)
	{
		Widget b = Make("drezinavpp_button.layout", x, y, w, h);
		if (!b)
		{
			Print("[Drezina] VPP Metro: the button was not created: " + text);
			return null;
		}
		if (!ButtonWidget.Cast(b) && m_LabelButtons.Count() == 0)
			Print("[Drezina] VPP Metro: the button is a " + b.ClassName() + ", not a ButtonWidget");
		// the same label as the headings of the window (those show), a little in from the left edge
		TextWidget label = MkLabel("", x + 0.008, y, w - 0.01, h);
		if (label)
		{
			m_LabelButtons.Insert(b);
			m_ButtonLabels.Insert(label);
		}
		else
		{
			Print("[Drezina] VPP Metro: no caption label for the button " + text);
		}
		SetButtonText(b, text);
		return b;
	}

	protected void SetButtonText(Widget b, string text)
	{
		if (!b)
			return;
		int at = m_LabelButtons.Find(b);
		if (at >= 0)
		{
			TextWidget label = TextWidget.Cast(m_ButtonLabels[at]);
			if (label)
				label.SetText(text);
		}
	}

	protected EditBoxWidget MkEdit(float x, float y, float w, float h)
	{
		return EditBoxWidget.Cast(Make("drezinavpp_edit.layout", x, y, w, h));
	}

	protected void SetEdit(EditBoxWidget e, string text)
	{
		if (e)
			e.SetText(text);
	}

	protected string Val(EditBoxWidget e)
	{
		if (!e)
			return "";
		string t = e.GetText();
		t.TrimInPlace();
		return t;
	}

	protected Widget CmdButton(string text, string command, float x, float y, float w, float h)
	{
		Widget b = MkButton(text, x, y, w, h);
		if (b)
		{
			m_CmdButtons.Insert(b);
			m_CmdTexts.Insert(command);
		}
		return b;
	}

	// the command of a button with the values of the fields; "" = a needed field is empty
	protected string CommandOf(int index)
	{
		string c = m_CmdTexts[index];
		string metroAuto = Val(m_EdMetroAuto);
		if (metroAuto == "")
			metroAuto = "25";
		string railAuto = Val(m_EdRailAuto);
		if (railAuto == "")
			railAuto = "15";
		c.Replace("{metroauto}", metroAuto);
		c.Replace("{railauto}", railAuto);
		c.Replace("{depth}", Val(m_EdDepth));
		c.Replace("{railid}", Val(m_EdRailId));
		if (c.Contains("{tp}"))
		{
			string tp = Val(m_EdTp);
			if (tp == "")
				return "";
			c.Replace("{tp}", tp);
		}
		c.TrimInPlace();
		return c;
	}

	protected TextListboxWidget MkList(float x, float y, float w, float h)
	{
		return TextListboxWidget.Cast(Make("drezinavpp_list.layout", x, y, w, h));
	}

	protected void Say(string text)
	{
		if (m_Status)
			m_Status.SetText(text);
	}

	// ---------------------------------------------------------------- data

	protected void Load()
	{
		m_Lines.Clear();
		m_Cross.Clear();
		m_Ver = DrezinaMetroMap.s_Version;
		array<ref DrezinaMetroLine> lines = new array<ref DrezinaMetroLine>();
		array<ref DrezinaMetroCross> cross = new array<ref DrezinaMetroCross>();
		DrezinaMetroMap.CollectFull(lines, cross, 40.0);
		// sorted by line number
		foreach (DrezinaMetroLine l : lines)
		{
			int at = m_Lines.Count();
			for (int k = 0; k < m_Lines.Count(); k++)
			{
				if (m_Lines[k].Id > l.Id)
				{
					at = k;
					break;
				}
			}
			m_Lines.InsertAt(l, at);
		}
		foreach (DrezinaMetroCross c : cross)
			m_Cross.Insert(c);
		string listsOk = "нет";
		if (m_LineList && m_PointList)
			listsOk = "есть";
		Print("[Drezina] окно Metro: линий " + m_Lines.Count() + ", пересечений " + m_Cross.Count() + ", данных с сервера " + DrezinaTunnelManager.Get().m_ClientTunnels.Count() + ", списки " + listsOk + ", подписей кнопок " + m_ButtonLabels.Count() + " (v4)");
		if (m_Lines.Count() > 0)
			Say("Линий: " + m_Lines.Count() + ", пересечений: " + m_Cross.Count());
		FillLines();
		FillPoints();
		Redraw();
	}

	protected int Color(int index)
	{
		array<int> pal = {0xFFE04A3A, 0xFF3FA7E0, 0xFF58C24A, 0xFFE8B23A, 0xFFB063D8, 0xFF3AD0C0, 0xFFE87AB0, 0xFFC8C8C8};
		return pal[index % pal.Count()];
	}

	protected string Grid(vector p)
	{
		int gx = p[0] / 100;
		int gz = p[2] / 100;
		return "кв. " + gx.ToStringLen(3) + " " + gz.ToStringLen(3);
	}

	protected string Km(float m)
	{
		if (m < 1000)
			return Math.Round(m).ToString() + " м";
		float km = Math.Round(m / 100) / 10;
		return km.ToString() + " км";
	}

	protected string Kind(DrezinaMetroCross c)
	{
		if (c.Tee)
			return "Т-развязка";
		if (c.Ring)
			return "кольцо";
		return "два съезда";
	}

	// how far along the line a point lies (index of the nearest axis point)
	protected int Along(DrezinaMetroLine l, vector p)
	{
		int best = 0;
		float bestD = -1;
		for (int i = 0; i < l.Axis.Count(); i++)
		{
			vector q = l.Axis[i];
			float d = (q[0] - p[0]) * (q[0] - p[0]) + (q[2] - p[2]) * (q[2] - p[2]);
			if (bestD < 0 || d < bestD)
			{
				bestD = d;
				best = i;
			}
		}
		return best;
	}

	protected void FillLines()
	{
		if (!m_LineList)
			return;
		m_LineList.ClearItems();
		for (int i = 0; i < m_Lines.Count(); i++)
		{
			DrezinaMetroLine l = m_Lines[i];
			int nx = 0;
			foreach (DrezinaMetroCross c : m_Cross)
			{
				if (c.A == l.Id || c.B == l.Id)
					nx++;
			}
			int r = m_LineList.AddItem("M" + l.Id + "   " + Km(l.LenM) + "   пересечений: " + nx, null, 0);
			m_LineList.SetItemColor(r, 0, Color(i));
		}
		if (m_Sel >= m_Lines.Count())
			m_Sel = -1;
		if (m_Sel >= 0)
			m_LineList.SelectRow(m_Sel);
		m_LastRow = m_LineList.GetSelectedRow();
		if (m_Lines.Count() == 0)
			Say("Метро не построено");
	}

	protected void AddPoint(vector p, string name, int color)
	{
		m_PointPos.Insert(p);
		m_PointName.Insert(name);
		int r = m_PointList.AddItem(name + "  —  " + Grid(p), null, 0);
		m_PointList.SetItemColor(r, 0, color);
	}

	protected void FillPoints()
	{
		if (!m_PointList)
			return;
		m_PointList.ClearItems();
		m_PointPos.Clear();
		m_PointName.Clear();
		m_LastPoint = -1;
		if (m_Sel < 0 || m_Sel >= m_Lines.Count())
		{
			if (m_Info)
				m_Info.SetText("Выберите линию в списке");
			return;
		}
		DrezinaMetroLine sl = m_Lines[m_Sel];
		int white = ARGB(255, 235, 235, 235);
		int accent = ARGB(255, 233, 163, 61);

		string startName = "НАЧАЛО: вход A";
		if (sl.JoinA > 0)
			startName = "НАЧАЛО: примыкает к M" + sl.JoinA + " (Т-развязка)";
		AddPoint(sl.A, startName, white);

		// crossings in order along the line
		array<DrezinaMetroCross> mine = new array<DrezinaMetroCross>();
		array<int> order = new array<int>();
		foreach (DrezinaMetroCross mc : m_Cross)
		{
			if (mc.A != sl.Id && mc.B != sl.Id)
				continue;
			if (mc.Tee && mc.B == sl.Id)
				continue;   // its own joined end: already the start / end
			int along = Along(sl, mc.Spot);
			int at = order.Count();
			for (int k = 0; k < order.Count(); k++)
			{
				if (order[k] > along)
				{
					at = k;
					break;
				}
			}
			order.InsertAt(along, at);
			mine.InsertAt(mc, at);
		}
		foreach (DrezinaMetroCross xc : mine)
		{
			int other = xc.B;
			if (other == sl.Id)
				other = xc.A;
			string xname = "ПЕРЕСЕЧЕНИЕ с M" + other + " (" + Kind(xc) + ")";
			if (xc.Tee)
				xname = "ПРИМЫКАЕТ M" + other + " (Т-развязка)";
			AddPoint(xc.Spot, xname, accent);
		}

		string endName = "КОНЕЦ: вход B";
		if (sl.JoinB > 0)
			endName = "КОНЕЦ: примыкает к M" + sl.JoinB + " (Т-развязка)";
		AddPoint(sl.B, endName, white);

		if (m_Info)
		{
			string info = "M" + sl.Id + ": " + Km(sl.LenM) + ",  " + Grid(sl.A) + "  →  " + Grid(sl.B);
			if (sl.Zone)
				info += "  (тоннель в локации за картой)";
			m_Info.SetText(info);
		}
	}

	// ---------------------------------------------------------------- map

	protected void Fit(array<vector> pts)
	{
		if (!m_Map || pts.Count() == 0)
			return;
		float x0 = pts[0][0];
		float x1 = x0;
		float z0 = pts[0][2];
		float z1 = z0;
		foreach (vector p : pts)
		{
			x0 = Math.Min(x0, p[0]);
			x1 = Math.Max(x1, p[0]);
			z0 = Math.Min(z0, p[2]);
			z1 = Math.Max(z1, p[2]);
		}
		float size = Math.Max(x1 - x0, z1 - z0);
		m_Map.SetScale(Math.Clamp(size * 1.6 / 15360.0, 0.05, 1.0));
		m_Map.SetMapPos(Vector((x0 + x1) * 0.5, 0, (z0 + z1) * 0.5));
	}

	protected void FitLine()
	{
		if (m_Sel < 0 || m_Sel >= m_Lines.Count())
		{
			FitAll();
			return;
		}
		Fit(m_Lines[m_Sel].Axis);
	}

	protected void FitAll()
	{
		array<vector> all = new array<vector>();
		foreach (DrezinaMetroLine l : m_Lines)
		{
			foreach (vector p : l.Axis)
				all.Insert(p);
		}
		Fit(all);
	}

	protected void Redraw()
	{
		if (!m_Map)
			return;
		m_Map.ClearUserMarks();
		string dot = TEX + "drezina_map_dot_ca.paa";
		string gate = TEX + "drezina_map_gate_ca.paa";
		string cross = TEX + "drezina_map_cross_ca.paa";
		for (int i = 0; i < m_Lines.Count(); i++)
		{
			DrezinaMetroLine l = m_Lines[i];
			int color = Color(i);
			if (m_Sel >= 0 && m_Sel != i)
				color = (color & 0x00FFFFFF) | 0x80000000;
			for (int k = 1; k < l.Axis.Count() - 1; k++)
				m_Map.AddUserMark(l.Axis[k], "", color, dot);
			if (l.JoinA <= 0)
				m_Map.AddUserMark(l.A, "M" + l.Id + " начало", color, gate);
			if (l.JoinB <= 0)
				m_Map.AddUserMark(l.B, "M" + l.Id + " конец", color, gate);
		}
		foreach (DrezinaMetroCross c : m_Cross)
			m_Map.AddUserMark(c.Spot, "M" + c.A + " × M" + c.B, ARGB(255, 235, 235, 235), cross);
		if (m_HasFocus)
			m_Map.AddUserMark(m_Focus, "► " + m_FocusName, ARGB(255, 233, 163, 61), "\\DZ\\gear\\navigation\\data\\map_viewpoint_ca.paa");
		PlayerBase me = PlayerBase.Cast(GetGame().GetPlayer());
		if (me)
			m_Map.AddUserMark(me.GetPosition(), "Я", ARGB(255, 255, 255, 255), "\\DZ\\gear\\navigation\\data\\map_viewpoint_ca.paa");
	}

	override void HideBrokenWidgets(bool state)
	{
		if (m_Map)
			m_Map.Show(!state);
	}

	// ---------------------------------------------------------------- update / input


	// ---- moving the window by its header (own dragging: the engine's drag left a ghost of the header)
	protected bool m_WinDrag;
	protected bool m_WinMouseWas;
	protected int m_WinDragX;
	protected int m_WinDragY;
	protected float m_WinStartX;
	protected float m_WinStartY;

	protected void UpdateWindowDrag()
	{
		if (!M_SUB_WIDGET || !m_TitlePanel)
			return;
		bool down = (GetMouseState(MouseState.LEFT) & MB_PRESSED_MASK) != 0;
		int mx;
		int my;
		GetMousePos(mx, my);
		if (down && !m_WinMouseWas)
		{
			float hx;
			float hy;
			float hw;
			float hh;
			m_TitlePanel.GetScreenPos(hx, hy);
			m_TitlePanel.GetScreenSize(hw, hh);
			// the close button at the right end is not a handle
			if (mx >= hx && mx <= hx + hw - 40 && my >= hy && my <= hy + hh)
			{
				m_WinDrag = true;
				m_WinDragX = mx;
				m_WinDragY = my;
				M_SUB_WIDGET.GetPos(m_WinStartX, m_WinStartY);
			}
		}
		if (!down)
			m_WinDrag = false;
		if (m_WinDrag)
			M_SUB_WIDGET.SetPos(m_WinStartX + mx - m_WinDragX, m_WinStartY + my - m_WinDragY);
		m_WinMouseWas = down;
	}

	override void OnUpdate(float timeslice)
	{
		super.OnUpdate(timeslice);
		if (!m_Init || !IsSubMenuVisible())
			return;
		UpdateWindowDrag();

		// new data from the server (a line built / deleted)
		if (DrezinaMetroMap.s_Version != m_Ver)
		{
			int keepId = -1;
			if (m_Sel >= 0 && m_Sel < m_Lines.Count())
				keepId = m_Lines[m_Sel].Id;
			m_Sel = -1;
			Load();
			for (int i = 0; i < m_Lines.Count(); i++)
			{
				if (m_Lines[i].Id == keepId)
					m_Sel = i;
			}
			if (m_Sel < 0)
				m_HasFocus = false;
			FillLines();
			FillPoints();
			Redraw();
		}

		// a click on the lists (the selection is checked every frame)
		int row = m_LineList.GetSelectedRow();
		if (row != m_LastRow)
		{
			m_LastRow = row;
			m_Sel = row;
			m_HasFocus = false;
			Disarm();
			FillPoints();
			FitLine();
			Redraw();
		}
		int pr = m_PointList.GetSelectedRow();
		if (pr != m_LastPoint)
		{
			m_LastPoint = pr;
			if (pr >= 0 && pr < m_PointPos.Count())
			{
				m_HasFocus = true;
				m_Focus = m_PointPos[pr];
				m_FocusName = m_PointName[pr];
				if (m_Map)
				{
					m_Map.SetScale(0.06);
					m_Map.SetMapPos(m_Focus);
				}
				Say(m_FocusName + ": " + Grid(m_Focus) + "  (X " + Math.Round(m_Focus[0]) + ", Z " + Math.Round(m_Focus[2]) + ")");
				Redraw();
			}
		}

		if (DrezinaMetroMap.s_MsgVersion != m_MsgVer)
		{
			m_MsgVer = DrezinaMetroMap.s_MsgVersion;
			if (DrezinaMetroMap.s_LastMsg != "")
				Say(DrezinaMetroMap.s_LastMsg);
		}

		m_Redraw += timeslice;
		if (m_Redraw > 1)
		{
			m_Redraw = 0;
			Redraw();
		}
	}

	protected void Disarm()
	{
		m_DelArm = 0;
		SetButtonText(m_BtnDelete, "Удалить линию");
	}

	override bool OnClick(Widget w, int x, int y, int button)
	{
		if (super.OnClick(w, x, y, button))
			return true;
		int cmdIndex = m_CmdButtons.Find(w);
		if (cmdIndex >= 0)
		{
			string command = CommandOf(cmdIndex);
			if (command == "")
			{
				Say("Заполните поле рядом с кнопкой");
				return true;
			}
			DrezinaMetroMap.SendCommand(command);
			Say("> " + command);
			return true;
		}
		if (w == m_BtnLine)
		{
			m_HasFocus = false;
			FitLine();
			Redraw();
			return true;
		}
		if (w == m_BtnAll)
		{
			m_HasFocus = false;
			FitAll();
			Redraw();
			return true;
		}
		if (w == m_BtnReload)
		{
			Load();
			Say("Линий: " + m_Lines.Count() + ", пересечений: " + m_Cross.Count());
			return true;
		}
		if (w == m_BtnDelete)
		{
			if (m_Sel < 0 || m_Sel >= m_Lines.Count())
			{
				Say("Сначала выберите линию в списке");
				return true;
			}
			int id = m_Lines[m_Sel].Id;
			if (m_DelArm != id)
			{
				m_DelArm = id;
				SetButtonText(m_BtnDelete, "Точно M" + id + "?");
				Say("Удалить M" + id + " вместе с путём, входами и развязками? Нажмите ещё раз.");
				return true;
			}
			Disarm();
			// the same as /metro del <id>: the server checks Drezina:Admin and sends new data to everybody
			DrezinaMetroMap.RequestDelete(id);
			Say("M" + id + ": запрос на удаление отправлен");
			return true;
		}
		return false;
	}
};
