#include<Windows.h>
#include<string>
#include<d2d1.h>
#pragma comment(lib,"d2d1.lib")
#include<dwrite.h>
#pragma comment(lib,"dwrite.lib")

LRESULT __stdcall MessageProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
	switch (msg) {
	case WM_QUIT:
	case WM_CLOSE:
	case WM_DESTROY:
		//SteamAPI_Shutdown();
		PostQuitMessage(0);
		break;
	}
	return DefWindowProcW(hwnd, msg, wp, lp);
}

void Update();
void Render();

D2D1_COLOR_F cCrimson = D2D1::ColorF(D2D1::ColorF::Crimson);
D2D1_COLOR_F cBlack = D2D1::ColorF(D2D1::ColorF::Black);
D2D1_COLOR_F cWhite = D2D1::ColorF(D2D1::ColorF::White);
D2D1_COLOR_F cRed = D2D1::ColorF(D2D1::ColorF::Red);

HWND hwnd_;

ID2D1Factory* _D2DFactory_ = nullptr;//D2D工厂
ID2D1HwndRenderTarget* _hwndRenderTarget_ = nullptr;//渲染目标（指定窗口DC和区域）

ID2D1BitmapRenderTarget* _bitmapRenderTarget_ = nullptr;
ID2D1SolidColorBrush* _solidColorBrush_ = nullptr;//颜色画刷

IDWriteFactory* _DWriteFactory_ = nullptr;//文字工厂


int __stdcall WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
	{
		WNDCLASSEX wnd;//准备WNDCLASSEX
		ZeroMemory(&wnd, sizeof(WNDCLASSEX));//清空WNDCLASS内存空间，准备填写
		wnd.cbSize = sizeof(WNDCLASSEX);
		wnd.hCursor = LoadCursor(NULL, IDC_ARROW);
		wnd.cbClsExtra = 0;
		wnd.cbWndExtra = 0;
		wnd.hInstance = hInstance;
		wnd.lpszClassName = L"XClass";//窗口类名
		wnd.style = CS_HREDRAW | CS_VREDRAW;
		wnd.hbrBackground = (HBRUSH)COLOR_WINDOW;
		wnd.lpfnWndProc = MessageProc;//回调过程

		if (!RegisterClassExW(&wnd)) {
			MessageBox(NULL, L"register window class failed", L"err", MB_OK);
		}

		RECT rect = { 0,0,3840,1080 };//准备生成窗口尺寸，预设定绘图区尺寸（单位像素）
		AdjustWindowRectEx(&rect, WS_OVERLAPPEDWINDOW, FALSE, WS_EX_OVERLAPPEDWINDOW);//根据绘图区尺寸生成窗口尺寸

		hwnd_ = CreateWindowEx(WS_EX_OVERLAPPEDWINDOW, L"XClass", L"窗口程序", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
			rect.right - rect.left, rect.bottom - rect.top, NULL, NULL, hInstance, 0);

		if (!hwnd_) {
			MessageBox(NULL, L"create window failed", L"err", MB_OK);
			return 0;
		};

		ShowWindow(hwnd_, SW_SHOW);//显示窗口
		UpdateWindow(hwnd_);//刷新窗口
		SetFocus(hwnd_);//聚焦窗口
	}

	//初始化D2D工厂
	HRESULT res = D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &_D2DFactory_);
	if (res != S_OK) {
		MessageBox(NULL, L"D2D1CreateFactory失败！", L"Err", 0);
		return 0;
	}

	//初始化文字工厂
	res = DWriteCreateFactory(DWRITE_FACTORY_TYPE::DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), reinterpret_cast<IUnknown**>(&_DWriteFactory_));
	if (res != S_OK) {
		MessageBox(NULL, L"DWriteCreateFactory失败！", L"Err", 0);
		return 0;
	}

	//初始化渲染目标
	res = _D2DFactory_->CreateHwndRenderTarget(D2D1::RenderTargetProperties(),
		D2D1::HwndRenderTargetProperties(hwnd_, D2D1::SizeU(3840, 1080)),
		&_hwndRenderTarget_);
	if (res != S_OK) {
		MessageBox(NULL, L"CreateHwndRenderTarget失败！", L"Err", 0);
		return 0;
	}

	//创建渲染图层
	_hwndRenderTarget_->CreateCompatibleRenderTarget(&_bitmapRenderTarget_);

	//初始化图层画刷
	res = _bitmapRenderTarget_->CreateSolidColorBrush(D2D1::ColorF(0, 0, 0, 0), &_solidColorBrush_);
	if (res != S_OK) {
		MessageBox(NULL, L"CreateSolidColorBrush失败！", L"Err", 0);
		return 0;
	}

	MSG msg = { 0 };//准备接收消息
	msg.message = WM_NULL;//清空消息内容
	while (msg.message != WM_QUIT) {
		if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {//从消息队列中获取消息（非阻塞式）
			TranslateMessage(&msg);//转换消息
			DispatchMessage(&msg);//分发消息到窗口过程（把消息传递给Windows，由Windows调用窗口过程，窗口过程处理消息）
		}
		else {/////////////////////////////////////////////////////////////主程序循环
			Update();
			Render();
		}
	}

	return 0;
}

void Update() {

}


void ShowTextLT(std::wstring wstr, std::wstring fontfamily,D2D_POINT_2F& pos) {
	//IDWriteFontCollection* _fontCollection;
	//_DWriteFactory_->CreateCustomFontCollection(,)
	IDWriteTextFormat* _textFormat;
	_DWriteFactory_->CreateTextFormat(fontfamily.c_str(), NULL, DWRITE_FONT_WEIGHT_NORMAL,
		DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
		52, L"", &_textFormat);
	_textFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);//设置文字对齐
	_textFormat->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);//设置段落对齐
	_textFormat->SetWordWrapping(DWRITE_WORD_WRAPPING::DWRITE_WORD_WRAPPING_NO_WRAP);//设置为单行文字
	//DWRITE_WORD_WRAPPING_CHARACTER		换行，单词会断
	//DWRITE_WORD_WRAPPING_EMERGENCY_BREAK	换行，不断单词
	//DWRITE_WORD_WRAPPING_NO_WRAP			单行
	//DWRITE_WORD_WRAPPING_WHOLE_WORD		换行，不断单词
	//DWRITE_WORD_WRAPPING_WRAP				换行，不断单词

	IDWriteTextLayout* _textLayout = nullptr;
	wstr += L"——" + fontfamily;
	_DWriteFactory_->CreateTextLayout(wstr.c_str(), wstr.length(), _textFormat, 0, 0, &_textLayout);
	_textFormat->Release();
	DWRITE_TEXT_METRICS textMetrics;
	_textLayout->GetMetrics(&textMetrics);



	_solidColorBrush_->SetColor(cWhite);
	_bitmapRenderTarget_->DrawTextLayout(pos, _textLayout, _solidColorBrush_);
	_textLayout->Release();
	D2D1_RECT_F rectMetrics = { pos.x,pos.y,pos.x + textMetrics.width,pos.y + textMetrics.height };
	_solidColorBrush_->SetColor(D2D1::ColorF(D2D1::ColorF::Blue, 0.5f));
	_bitmapRenderTarget_->DrawRectangle(rectMetrics, _solidColorBrush_);
	pos.y += textMetrics.height;
}

std::wstring testWstr = L"Hello World, This's a little STUDIO.熙来攘往，目之所及。1234567890";
double hdis = 58;
void Render() {
	_bitmapRenderTarget_->BeginDraw();
	D2D_POINT_2F pos = { 5,5 };
	//*ShowTextLT(testWstr, L"默认", pos); 
	//ShowTextLT(testWstr, L"Abadi MT", pos); 
	//ShowTextLT(testWstr, L"Agency FB", pos); 
	//ShowTextLT(testWstr, L"Aharoni Bold", pos); 
	//ShowTextLT(testWstr, L"Aldhabi", pos); 
	//ShowTextLT(testWstr, L"Algerian", pos); 
	//ShowTextLT(testWstr, L"Almanac MT", pos); 
	//ShowTextLT(testWstr, L"American Uncial", pos); 
	//ShowTextLT(testWstr, L"Andale Mono", pos); 
	//ShowTextLT(testWstr, L"Andalus", pos); 
	//ShowTextLT(testWstr, L"Andy", pos); 
	//ShowTextLT(testWstr, L"AngsanaUPC", pos); 
	//ShowTextLT(testWstr, L"Angsana New", pos); 
	//ShowTextLT(testWstr, L"Aparajita", pos); 
	//ShowTextLT(testWstr, L"Arabic Transparent", pos); 
	//ShowTextLT(testWstr, L"Arabic Typesetting", pos); 
	//*ShowTextLT(testWstr, L"Arial", pos); 
	//ShowTextLT(testWstr, L"Arial Black", pos); 
	//ShowTextLT(testWstr, L"Arial Narrow", pos); 
	//ShowTextLT(testWstr, L"Arial Narrow Special", pos); 
	//ShowTextLT(testWstr, L"Arial Rounded MT", pos); 
	//ShowTextLT(testWstr, L"Arial Special", pos); 
	//*ShowTextLT(testWstr, L"Arial Unicode MS", pos); 
	//ShowTextLT(testWstr, L"Augsburger Initials", pos); 
	//ShowTextLT(testWstr, L"Avenir Next LT Pro", pos); 
	//*ShowTextLT(testWstr, L"Bahnschrift", pos); 
	//ShowTextLT(testWstr, L"Baskerville Old Face", pos); 
	//ShowTextLT(testWstr, L"Batang& BatangChe", pos); 
	//ShowTextLT(testWstr, L"Bauhaus 93", pos); 
	//ShowTextLT(testWstr, L"Beesknees ITC", pos); 
	//ShowTextLT(testWstr, L"Bell MT", pos); 
	//ShowTextLT(testWstr, L"Bembo", pos); 
	//ShowTextLT(testWstr, L"Berlin Sans FB", pos); 
	//ShowTextLT(testWstr, L"Bernard MT Condensed", pos); 
	//ShowTextLT(testWstr, L"Bickley Script", pos); 
	//ShowTextLT(testWstr, L"Biome", pos); 
	//ShowTextLT(testWstr, L"BIZ UDGothic", pos); 
	//ShowTextLT(testWstr, L"BIZ UDMincho Medium", pos); 
	//ShowTextLT(testWstr, L"Blackadder ITC", pos); 
	//ShowTextLT(testWstr, L"Bodoni MT", pos); 
	//ShowTextLT(testWstr, L"Bodoni MT Condensed", pos); 
	//ShowTextLT(testWstr, L"Bon Apetit MT", pos); 
	//ShowTextLT(testWstr, L"Bookman Old Style", pos); 
	//ShowTextLT(testWstr, L"Bookshelf Symbol", pos); 
	//ShowTextLT(testWstr, L"Book Antiqua", pos); 
	//ShowTextLT(testWstr, L"Bradley Hand ITC", pos); 
	//ShowTextLT(testWstr, L"Braggadocio", pos); 
	//ShowTextLT(testWstr, L"BriemScript", pos); 
	//ShowTextLT(testWstr, L"Britannic Bold", pos); 
	//ShowTextLT(testWstr, L"Broadway", pos); 
	//ShowTextLT(testWstr, L"BrowalliaUPC", pos); 
	//ShowTextLT(testWstr, L"Browallia New", pos); 
	//ShowTextLT(testWstr, L"Brush Script MT", pos); 
	//*ShowTextLT(testWstr, L"Calibri", pos); 
	//ShowTextLT(testWstr, L"Californian FB", pos); 
	//ShowTextLT(testWstr, L"Calisto MT", pos); 
	//*ShowTextLT(testWstr, L"Cambria", pos); 
	//ShowTextLT(testWstr, L"Cambria Math", pos); 
	//*ShowTextLT(testWstr, L"Candara", pos); //可爱，数字
	//ShowTextLT(testWstr, L"Cariadings", pos); 
	//ShowTextLT(testWstr, L"Castellar", pos); 
	//ShowTextLT(testWstr, L"Cavolini", pos); 
	//ShowTextLT(testWstr, L"Centaur", pos); 
	//ShowTextLT(testWstr, L"Century", pos); 
	//ShowTextLT(testWstr, L"Century Gothic", pos); 
	//ShowTextLT(testWstr, L"Century Schoolbook", pos); 
	//ShowTextLT(testWstr, L"Chiller", pos); 
	//ShowTextLT(testWstr, L"Colonna MT", pos); 
	//*ShowTextLT(testWstr, L"Comic Sans MS", pos); //可爱，油笔手写
	//*ShowTextLT(testWstr, L"Consolas", pos); //正式，方（宽）
	//*ShowTextLT(testWstr, L"Constantia", pos); //正式，数字
	//ShowTextLT(testWstr, L"Contemporary Brush", pos); 
	//ShowTextLT(testWstr, L"Cooper Black", pos); 
	//ShowTextLT(testWstr, L"Copperplate Gothic", pos); 
	//*ShowTextLT(testWstr, L"Corbel", pos); //正式，小，数字
	//ShowTextLT(testWstr, L"CordiaUPC", pos); 
	//ShowTextLT(testWstr, L"Cordia New", pos); 
	//ShowTextLT(testWstr, L"Courier New", pos); //正式，扁（宽），强制对齐
	//ShowTextLT(testWstr, L"Curlz MT", pos); 
	//ShowTextLT(testWstr, L"Dante", pos); 
	//ShowTextLT(testWstr, L"DaunPenh", pos); 
	//ShowTextLT(testWstr, L"David", pos); 
	//ShowTextLT(testWstr, L"Daytona", pos); 
	//ShowTextLT(testWstr, L"Desdemona", pos); 
	//ShowTextLT(testWstr, L"DFKai - SB", pos); 
	//ShowTextLT(testWstr, L"DilleniaUPC", pos); 
	//ShowTextLT(testWstr, L"Directions MT", pos); 
	//ShowTextLT(testWstr, L"DokChampa", pos); 
	//ShowTextLT(testWstr, L"Dotum & DotumChe", pos); 
	//ShowTextLT(testWstr, L"Ebrima", pos); 
	//ShowTextLT(testWstr, L"Eckmann", pos); 
	//ShowTextLT(testWstr, L"Edda", pos); 
	//ShowTextLT(testWstr, L"Edwardian Script ITC", pos); 
	//ShowTextLT(testWstr, L"Elephant", pos); 
	//ShowTextLT(testWstr, L"Engravers MT", pos); 
	//ShowTextLT(testWstr, L"Enviro", pos); 
	//ShowTextLT(testWstr, L"Eras ITC", pos); 
	//ShowTextLT(testWstr, L"Estrangelo Edessa", pos); 
	//ShowTextLT(testWstr, L"EucrosiaUPC", pos); 
	//ShowTextLT(testWstr, L"Euphemia", pos); 
	//ShowTextLT(testWstr, L"Eurostile", pos); 
	//*ShowTextLT(testWstr, L"FangSong", pos); //中文宋体
	//ShowTextLT(testWstr, L"Felix Titling", pos); 
	//ShowTextLT(testWstr, L"Fine Hand", pos); 
	//ShowTextLT(testWstr, L"Fixed Miriam Transparent", pos); 
	//ShowTextLT(testWstr, L"Flexure", pos); 
	//ShowTextLT(testWstr, L"Footlight MT", pos); 
	//ShowTextLT(testWstr, L"Forte", pos); 
	//*ShowTextLT(testWstr, L"Franklin Gothic", pos); //粗，紧凑
	//ShowTextLT(testWstr, L"Franklin Gothic Medium", pos); 
	//ShowTextLT(testWstr, L"FrankRuehl", pos); 
	//ShowTextLT(testWstr, L"FreesiaUPC", pos); 
	//ShowTextLT(testWstr, L"Freestyle Script", pos); 
	//ShowTextLT(testWstr, L"French Script MT", pos); 
	//ShowTextLT(testWstr, L"Futura", pos); 
	//*ShowTextLT(testWstr, L"Gabriola", pos); //英文，艺术手写
	//ShowTextLT(testWstr, L"Gadugi", pos); 
	//ShowTextLT(testWstr, L"Garamond", pos); 
	//ShowTextLT(testWstr, L"Garamond MT", pos); 
	//ShowTextLT(testWstr, L"Gautami", pos); 
	//*ShowTextLT(testWstr, L"Georgia", pos);//数字跳动
	//ShowTextLT(testWstr, L"Georgia Ref", pos); 
	//ShowTextLT(testWstr, L"Gigi", pos); 
	//ShowTextLT(testWstr, L"Gill Sans MT", pos); 
	//ShowTextLT(testWstr, L"Gill Sans MT Condensed", pos); 
	//ShowTextLT(testWstr, L"Gisha", pos); 
	//ShowTextLT(testWstr, L"Gloucester", pos); 
	//ShowTextLT(testWstr, L"Goudy Old Style", pos); 
	//ShowTextLT(testWstr, L"Goudy Stout", pos); 
	//ShowTextLT(testWstr, L"Gradl", pos); 
	//ShowTextLT(testWstr, L"Grotesque", pos); 
	//ShowTextLT(testWstr, L"Gulim& GulimChe", pos); 
	//ShowTextLT(testWstr, L"Gungsuh& GungsuhChe", pos); 
	//ShowTextLT(testWstr, L"Hadassah Friedlaender", pos);
	//ShowTextLT(testWstr, L"Haettenschweiler", pos);
	//ShowTextLT(testWstr, L"Harlow Solid Italic", pos);
	//ShowTextLT(testWstr, L"Harrington", pos);
	//ShowTextLT(testWstr, L"HGGothicE", pos);
	//ShowTextLT(testWstr, L"HGMinchoE", pos);
	//ShowTextLT(testWstr, L"HGSoeiKakugothicUB", pos);
	//ShowTextLT(testWstr, L"High Tower Text", pos);
	//ShowTextLT(testWstr, L"Holidays MT", pos);
	//ShowTextLT(testWstr, L"HoloLens MDL2 Assets", pos);
	//*ShowTextLT(testWstr, L"Impact", pos);//英文粗体
	//ShowTextLT(testWstr, L"Imprint MT Shadow", pos);
	//ShowTextLT(testWstr, L"Informal Roman", pos);
	//ShowTextLT(testWstr, L"IrisUPC", pos);
	//ShowTextLT(testWstr, L"Iskoola Pota", pos);
	//ShowTextLT(testWstr, L"JasmineUPC", pos);
	//*ShowTextLT(testWstr, L"Javanese Text", pos);
	//ShowTextLT(testWstr, L"Jokerman", pos);
	//ShowTextLT(testWstr, L"Juice ITC", pos);
	//*ShowTextLT(testWstr, L"KaiTi", pos);//楷体
	//ShowTextLT(testWstr, L"Kalinga", pos);
	//ShowTextLT(testWstr, L"Kartika", pos);
	//ShowTextLT(testWstr, L"Keystrokes MT", pos);
	//ShowTextLT(testWstr, L"Khmer UI", pos);
	//ShowTextLT(testWstr, L"Kigelia", pos);
	//ShowTextLT(testWstr, L"Kino MT", pos);
	//ShowTextLT(testWstr, L"KodchiangUPC", pos);
	//ShowTextLT(testWstr, L"Kokila", pos);
	//ShowTextLT(testWstr, L"Kristen ITC", pos);
	//ShowTextLT(testWstr, L"Kunstler Script", pos);
	//ShowTextLT(testWstr, L"Lao UI", pos);
	//ShowTextLT(testWstr, L"Latha", pos);
	//ShowTextLT(testWstr, L"LCD", pos);
	//ShowTextLT(testWstr, L"Leelawadee", pos);
	//ShowTextLT(testWstr, L"Levenim MT", pos);
	//ShowTextLT(testWstr, L"LilyUPC", pos);
	//ShowTextLT(testWstr, L"Lucida Blackletter", pos);
	//ShowTextLT(testWstr, L"Lucida Bright", pos);
	//ShowTextLT(testWstr, L"Lucida Bright Math", pos);
	//ShowTextLT(testWstr, L"Lucida Calligraphy", pos);
	//*ShowTextLT(testWstr, L"Lucida Console", pos);
	//ShowTextLT(testWstr, L"Lucida Fax", pos);
	//ShowTextLT(testWstr, L"Lucida Handwriting", pos);
	//ShowTextLT(testWstr, L"Lucida Sans", pos);
	//ShowTextLT(testWstr, L"Lucida Sans Typewriter", pos);
	//*ShowTextLT(testWstr, L"Lucida Sans Unicode", pos);
	//ShowTextLT(testWstr, L"Magneto", pos);
	//ShowTextLT(testWstr, L"Maiandra GD", pos);
	//*ShowTextLT(testWstr, L"Malgun Gothic", pos);
	//ShowTextLT(testWstr, L"Mangal", pos);
	//ShowTextLT(testWstr, L"Map Symbols", pos);
	//*ShowTextLT(testWstr, L"Marlett", pos);//火星文
	//ShowTextLT(testWstr, L"Matisse ITC", pos);
	//ShowTextLT(testWstr, L"Matura MT Script Capitals", pos);
	//ShowTextLT(testWstr, L"McZee", pos);
	//ShowTextLT(testWstr, L"Mead Bold", pos);
	//ShowTextLT(testWstr, L"Meiryo", pos);
	//ShowTextLT(testWstr, L"Mercurius Script MT Bold", pos);
	//ShowTextLT(testWstr, L"Microsoft GothicNeo", pos);
	//ShowTextLT(testWstr, L"Microsoft Himalaya", pos);//清秀小字，英文
	//ShowTextLT(testWstr, L"Microsoft JhengHei", pos);
	//ShowTextLT(testWstr, L"Microsoft JhengHei UI", pos);
	//ShowTextLT(testWstr, L"Microsoft New Tai Lue", pos);
	//ShowTextLT(testWstr, L"Microsoft PhagsPa", pos);
	//ShowTextLT(testWstr, L"Microsoft Sans Serif", pos);
	//*ShowTextLT(testWstr, L"Microsoft Tai Le", pos);
	//*ShowTextLT(testWstr, L"Microsoft Uighur", pos);
	//ShowTextLT(testWstr, L"Microsoft YaHei", pos);
	//ShowTextLT(testWstr, L"Microsoft YaHei UI", pos);
	//*ShowTextLT(testWstr, L"Microsoft Yi Baiti", pos);
	//ShowTextLT(testWstr, L"MingLiU", pos);
	//ShowTextLT(testWstr, L"MingLiU - ExtB", pos);
	//ShowTextLT(testWstr, L"MingLiU_HKSCS", pos);
	//ShowTextLT(testWstr, L"MingLiU_HKSCS - ExtB", pos);
	//ShowTextLT(testWstr, L"Minion Web", pos);
	//ShowTextLT(testWstr, L"Miriam", pos);
	//ShowTextLT(testWstr, L"Miriam Fixed", pos);
	//ShowTextLT(testWstr, L"Mistral", pos);
	//ShowTextLT(testWstr, L"Modern Love", pos);
	//ShowTextLT(testWstr, L"Modern No. 20", pos);
	//*ShowTextLT(testWstr, L"Mongolian Baiti", pos);
	//ShowTextLT(testWstr, L"Monotype.com", pos);
	//ShowTextLT(testWstr, L"Monotype Corsiva", pos);
	//ShowTextLT(testWstr, L"Monotype Sorts", pos);
	//ShowTextLT(testWstr, L"MoolBoran", pos);
	//*ShowTextLT(testWstr, L"MS Gothic", pos);
	//ShowTextLT(testWstr, L"MS LineDraw", pos);
	//ShowTextLT(testWstr, L"MS Mincho", pos);
	//ShowTextLT(testWstr, L"MS Outlook", pos);
	//*ShowTextLT(testWstr, L"MS PGothic", pos);
	//ShowTextLT(testWstr, L"MS PMincho", pos);
	//ShowTextLT(testWstr, L"MS Reference", pos);
	//*ShowTextLT(testWstr, L"MS UI Gothic", pos);
	//ShowTextLT(testWstr, L"MT Extra", pos);
	//*ShowTextLT(testWstr, L"MV Boli", pos);
	ShowTextLT(testWstr, L"Myanmar Text", pos);
	//ShowTextLT(testWstr, L"Narkisim", pos);
	//ShowTextLT(testWstr, L"News Gothic MT", pos);
	//ShowTextLT(testWstr, L"New Caledonia", pos);
	//ShowTextLT(testWstr, L"Niagara", pos);
	//ShowTextLT(testWstr, L"Nirmala UI", pos);
	//ShowTextLT(testWstr, L"Nyala", pos);
	//ShowTextLT(testWstr, L"OCR - B - Digits", pos);
	//ShowTextLT(testWstr, L"OCRB", pos);
	//ShowTextLT(testWstr, L"OCR A Extended", pos);
	//ShowTextLT(testWstr, L"Old English Text MT", pos);
	//ShowTextLT(testWstr, L"Onyx", pos);
	//ShowTextLT(testWstr, L"Palace Script MT", pos);
	ShowTextLT(testWstr, L"Palatino Linotype", pos);
	//ShowTextLT(testWstr, L"Papyrus", pos);
	//ShowTextLT(testWstr, L"Parade", pos);
	//ShowTextLT(testWstr, L"Parchment", pos);
	//ShowTextLT(testWstr, L"Parties MT", pos);
	//ShowTextLT(testWstr, L"Peignot Medium", pos);
	//ShowTextLT(testWstr, L"Pepita MT", pos);
	//ShowTextLT(testWstr, L"Perpetua", pos);
	//ShowTextLT(testWstr, L"Perpetua Titling MT", pos);
	//ShowTextLT(testWstr, L"Placard Condensed", pos);
	//ShowTextLT(testWstr, L"Plantagenet Cherokee", pos);
	//ShowTextLT(testWstr, L"Playbill", pos);
	//ShowTextLT(testWstr, L"PMingLiU", pos);
	//ShowTextLT(testWstr, L"PMingLiU - ExtB", pos);
	//ShowTextLT(testWstr, L"Poor Richard", pos);
	//ShowTextLT(testWstr, L"Posterama", pos);
	//ShowTextLT(testWstr, L"Pristina", pos);
	//ShowTextLT(testWstr, L"Quire Sans", pos); 
	//ShowTextLT(testWstr, L"Sabon Next LT", pos);
	//ShowTextLT(testWstr, L"Sagona", pos);
	//ShowTextLT(testWstr, L"Sakkal Majalla", pos);
	//ShowTextLT(testWstr, L"Script MT Bold", pos);
	//ShowTextLT(testWstr, L"Segoe Chess", pos);
	ShowTextLT(testWstr, L"Segoe Print", pos);
	ShowTextLT(testWstr, L"Segoe Script", pos);
	//ShowTextLT(testWstr, L"Segoe UI", pos);
	//ShowTextLT(testWstr, L"Segoe UI Symbol", pos);
	//ShowTextLT(testWstr, L"Selawik", pos);
	//ShowTextLT(testWstr, L"Shonar Bangla", pos);
	//ShowTextLT(testWstr, L"Showcard Gothic", pos);
	//ShowTextLT(testWstr, L"Shruti", pos);
	//ShowTextLT(testWstr, L"Signs MT", pos);
	ShowTextLT(testWstr, L"SimHei", pos);
	//ShowTextLT(testWstr, L"Simplified Arabic Fixed", pos);
	ShowTextLT(testWstr, L"SimSun", pos);
	//ShowTextLT(testWstr, L"SimSun - ExtB", pos);
	//ShowTextLT(testWstr, L"Sitka", pos);
	ShowTextLT(testWstr, L"NSimSun", pos);
	//ShowTextLT(testWstr, L"Snap ITC", pos);
	//ShowTextLT(testWstr, L"Sports MT", pos);
	//ShowTextLT(testWstr, L"STCaiyun", pos);
	//ShowTextLT(testWstr, L"Stencil", pos);
	//ShowTextLT(testWstr, L"STFangsong", pos);
	//ShowTextLT(testWstr, L"STHupo", pos);
	//ShowTextLT(testWstr, L"STKaiti", pos);
	//ShowTextLT(testWstr, L"Stop", pos);
	//ShowTextLT(testWstr, L"STXihei", pos);
	//ShowTextLT(testWstr, L"STXingkai", pos);
	//ShowTextLT(testWstr, L"STXinwei", pos);
	//ShowTextLT(testWstr, L"STZhongsong", pos);
	ShowTextLT(testWstr, L"Sylfaen", pos);
	ShowTextLT(testWstr, L"Symbol", pos);
	ShowTextLT(testWstr, L"Tahoma", pos);
	//ShowTextLT(testWstr, L"Tempo Grunge", pos);
	//ShowTextLT(testWstr, L"Tempus Sans ITC", pos);
	//ShowTextLT(testWstr, L"Temp Installer Font", pos);
	//ShowTextLT(testWstr, L"The Hand", pos);
	//ShowTextLT(testWstr, L"The Serif Hand", pos);
	ShowTextLT(testWstr, L"Times New Roman", pos);
	//ShowTextLT(testWstr, L"Times New Roman Special", pos);
	//ShowTextLT(testWstr, L"Tisa Offc Serif Pro", pos);
	//ShowTextLT(testWstr, L"Traditional Arabic", pos);
	//ShowTextLT(testWstr, L"Transport MT", pos);
	ShowTextLT(testWstr, L"Trebuchet MS", pos);
	//ShowTextLT(testWstr, L"Tunga", pos);
	//ShowTextLT(testWstr, L"Tw Cen MT", pos);
	//ShowTextLT(testWstr, L"Univers", pos);
	//ShowTextLT(testWstr, L"Urdu Typesetting", pos);
	//ShowTextLT(testWstr, L"Utsaah", pos);
	//ShowTextLT(testWstr, L"Vacation MT", pos);
	//ShowTextLT(testWstr, L"Vani", pos);
	ShowTextLT(testWstr, L"Verdana", pos);
	//ShowTextLT(testWstr, L"Verdana Ref", pos);
	//ShowTextLT(testWstr, L"Vijaya", pos);
	//ShowTextLT(testWstr, L"Viner Hand ITC", pos);
	//ShowTextLT(testWstr, L"Vivaldi", pos);
	//ShowTextLT(testWstr, L"Vixar ASCI", pos);
	//ShowTextLT(testWstr, L"Vladimir Script", pos);
	//ShowTextLT(testWstr, L"Vrinda", pos);
	//ShowTextLT(testWstr, L"Walbaum", pos);
	ShowTextLT(testWstr, L"Webdings", pos);
	//ShowTextLT(testWstr, L"Westminster", pos);
	//ShowTextLT(testWstr, L"Wide Latin", pos);
	ShowTextLT(testWstr, L"Wingdings", pos);
	
	_bitmapRenderTarget_->EndDraw();

	_hwndRenderTarget_->BeginDraw();
	ID2D1Bitmap* _bitmap = nullptr;
	_bitmapRenderTarget_->GetBitmap(&_bitmap);
	_hwndRenderTarget_->DrawBitmap(_bitmap);
	_bitmap->Release();
	_hwndRenderTarget_->EndDraw();
}