#include "easy3d.h"
#include <math.h>

void Easy3D::Canvas::canvasToViewport(Easy3D::Vector3D& d, int x, int y)
{
	d.x = x * 1.0f / width;
	d.y = y * 1.0f / height;
	d.z = 1.0f;
	return;
}

void Easy3D::Canvas::putpixel(int x, int y,const Easy3D::ColorRGBA& color)
{
	int sx = x + width / 2;
	int sy = height / 2 - y;
	if (sx < 0 || sx > width) return;
	if (sy < 0 || sy > height) return;

	(reinterpret_cast<uint32_t*>(pixels))[(sy - 1) * width + sx] = color.color;

}

void Easy3D::RayTraceRender::render()
{
	if (!canvas || !sence)return;

	for(int x = -canvas->width / 2; x < canvas->width / 2; x++)
	{
		for (int y = -canvas->height / 2; y < canvas->height / 2; y++)
		{
			Vector3D d;
			canvas->canvasToViewport(d, x, y);
			ColorRGBA color = sence->traceRay(Vector3D(0, 0, 0), d, 1.0f, std::numeric_limits<float>::infinity(),3);
			canvas->putpixel(x, y, color);
		}
	}

}


Easy3DApp::Easy3DApp(int width, int height, const wchar_t* title): width(width), height(height),
	sence(new Easy3D::Sence),
	render(new Easy3D::RayTraceRender)
{
	initWindow(width, height, title);

	BITMAPINFO bi = { { sizeof(BITMAPINFOHEADER), width, -height, 1, 32, BI_RGB,
		width * height * 4, 0, 0, 0, 0 } };
	RECT rect = { 0, 0, width, height };
	HDC hDC = GetDC(hWnd);
	memDC = CreateCompatibleDC(hDC);
	ReleaseDC(hWnd, hDC);

	LPVOID ptr = nullptr;

	HBITMAP HBitmap = CreateDIBSection(memDC, &bi, DIB_RGB_COLORS, &ptr, 0, 0);
	if (HBitmap == NULL)
	{
		MessageBox(NULL, L"CreateDIBSection failed", L"Error", MB_OK);
		std::exit(-3);
	}

	HBITMAP oldBitmap = (HBITMAP)SelectObject(memDC, HBitmap);

	canvas = new Easy3D::Canvas(width, height, ptr);
	render->addCanvas(canvas);
	render->addSence(sence);
	
	AdjustWindowRect(&rect, GetWindowLong(hWnd, GWL_STYLE), 0);
	width = rect.right - rect.left;
	height = rect.bottom - rect.top;
	int sx = (GetSystemMetrics(SM_CXSCREEN) - width) / 2;
	int sy = (GetSystemMetrics(SM_CYSCREEN) - height) / 2;
	if (sy < 0) sy = 0;
	SetWindowPos(hWnd, NULL, sx, sy, width, height, (SWP_NOCOPYBITS | SWP_NOZORDER | SWP_SHOWWINDOW));
	SetForegroundWindow(hWnd);

	ShowWindow(hWnd, SW_SHOW);
}

Easy3DApp::~Easy3DApp()
{
	if (sence)delete sence;
	if (canvas)delete canvas;
	if (render)delete render;
}

void Easy3DApp::initWindow(int width, int height, const wchar_t* title)
{
	WNDCLASSW wc = {
		CS_BYTEALIGNCLIENT, 
		(WNDPROC)WndProcDef, 0, 0, 0,
		NULL, NULL, NULL, NULL, 
		L"easy ray-trace render" };

	wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
	wc.hInstance = GetModuleHandle(NULL);
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);
	if (!RegisterClass(&wc))
	{
		MessageBox(NULL, L"RegisterClass failed", L"Error", MB_OK);
		std::exit(-1);
	}

	hWnd = CreateWindowEx(0,L"easy ray-trace render", title,
		WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
		0, 0, 0, 0, NULL, NULL, wc.hInstance, this);
	if (hWnd == NULL)
	{
		MessageBox(NULL, L"CreateWindow failed", L"Error", MB_OK);
		std::exit(-2);
	}

}

void Easy3DApp::updateWindow()
{
	HDC hDC = GetDC(hWnd);
	BitBlt(hDC, 0, 0, width, height, memDC, 0, 0, SRCCOPY);
	ReleaseDC(hWnd, hDC);

}


void Easy3DApp::run()
{
	while(true)
	{
		MSG msg;
		if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
		{
			if (msg.message == WM_QUIT)
				break;
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
		else
		{
			render->render();
			updateWindow();
		}
		Sleep(1);
	}
}

LRESULT Easy3DApp::handleMessage(UINT message, WPARAM wParam, LPARAM lParam)
{

	switch (message)
	{
	//case WM_PAINT:
		// Handle paint message
		//break;
	case WM_DESTROY:
		PostQuitMessage(0);
		break;
	default:
		return DefWindowProc(hWnd, message, wParam, lParam);
	}
	return 0;

}

LRESULT WndProcDef(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	if (message == WM_NCCREATE)
	{
		const CREATESTRUCT* cs = reinterpret_cast<const CREATESTRUCT*>(lParam);
		Easy3DApp* const app = reinterpret_cast<Easy3DApp*>(cs->lpCreateParams);
		SetWindowLongPtr(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));
		SetWindowLongPtr(hWnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&Easy3DApp::WndProcThunk));
	}

	return DefWindowProc(hWnd, message, wParam, lParam);
}

Easy3D::Sence::Sence()
{
	spheres.push_back(Easy3D::Sqhere(Easy3D::Vector3D(0, -0.5f, 3), 0.5f, 500, 0.3f, Easy3D::ColorRGBA(255, 0, 0, 255)));
	spheres.push_back(Easy3D::Sqhere(Easy3D::Vector3D(-2, 0, 4), 1.0f, 600, 0.4f, Easy3D::ColorRGBA(0, 255, 0, 255)));
	spheres.push_back(Easy3D::Sqhere(Easy3D::Vector3D(2, 0, 4), 1.0f, 1000,  0.2f, Easy3D::ColorRGBA(0, 0, 255, 255)));
	spheres.push_back(Easy3D::Sqhere(Easy3D::Vector3D(0, -5001, 0),5000.0f, 1000 , 0.4f, Easy3D::ColorRGBA(255, 255, 0, 255)));
	//spheres.push_back(Easy3D::Sqhere(Easy3D::Vector3D(0, 1, 3), 0.05, 1,0.3f, Easy3D::ColorRGBA(255, 255, 255, 255)));

	lights.push_back(Easy3D::Light(Light::AMBIENT, 0.2f,Easy3D::Vector3D(0, 0, 0)));
	lights.push_back(Easy3D::Light(Light::POINT, 0.4f, Easy3D::Vector3D(-3, 2, -4)));
	lights.push_back(Easy3D::Light(Light::POINT, 0.5f, Easy3D::Vector3D(3, 2, 5)));
	//lights.push_back(Easy3D::Light(Light::DIRECTIONAL, 0.4f, Easy3D::Vector3D(1, 0, 0)));
}

Easy3D::ColorRGBA Easy3D::Sence::traceRay(const Vector3D& origin, const Vector3D& direction, float t_min, float t_max, int raytraceDepth)
{

	//一次光线追踪的颜色
	Easy3D::ColorRGBA groundColor = Easy3D::ColorRGBA(0, 0, 0, 255);
	Easy3D::ColorRGBA pixColor;
	Easy3D::ColorRGBA rlpixColor;
	Easy3D::Vector3D V = direction * -1;
	Easy3D::Vector3D N;
	Easy3D::Vector3D p;


	CloseRootAndSqhere crs = closeSqereAndt(origin, direction, t_min, t_max);
	
	if (crs.s.radius == 0) return groundColor;
	else {
		//计算交点的法向量和光照强度
		p = origin + direction * crs.t;
		N = p - crs.s.center;
		float l = computeLight(p, crs.s.specular, V, normalize(N));
		pixColor = crs.s.color * l;
	}

	//追踪次数为0或者遇到没有反射属性的物体，结束追踪
	if (raytraceDepth < 0 || crs.s.reflect <= 0) return pixColor;

	
	//计算反射光线
	Easy3D::Vector3D RL = reflectRey(V, N);
	//继续追踪光线,追踪反射光线，直接而递归即可
	rlpixColor = traceRay(p, RL, 0.001, t_max, raytraceDepth--);

	
	return pixColor *  (1 - crs.s.reflect) + rlpixColor * crs.s.reflect;
}

float Easy3D::Sence::computeLight(const Vector3D& pix, const int specular, const Vector3D& V, const Vector3D& normalVector)
{
	float lightIntensity = 0;

	Vector3D L;
	float t = 0;

	for (auto& light : lights)
	{
		switch (light.type)
		{
		case Light::AMBIENT:
			lightIntensity += light.intensity;
			break;
		case Light::POINT:
			L = light.position - pix;
			t = 1;
			break;
		case Light::DIRECTIONAL:
			L = light.direction;
			t = std::numeric_limits<float>::infinity();
			break;
		default:
			break;
		}

		//阴影检测没有交点说明无遮挡，有遮挡则跳过。
		//对于方向光，从点P出发的光线射向无穷远，射线的t值可以取无穷
		//对于点光，从点P出发的光线射向光源，如果中间有遮挡则t一定小于1大于0，如果无遮挡则t值等于1

		if(closeSqereAndt(pix, L, 0.001, t).s.radius != 0) continue;


		//简单漫反射模型,很好理解不解释
		float dotNL = dot(normalVector, L);
		if (dotNL > 0) lightIntensity += light.intensity * dotNL / (vectorLength(normalVector) * vectorLength(L));

		//简单近似镜面反射模型，计算高光
		/*
		* L是光线方向，N是法向量，R是反射光线方向，V是视线方向，R和V的夹角θ越小，镜面反射越强烈,θ为0度表示R全被反射到V
		90度表示没有R被反射到V。
		因此考虑 Cosθ为镜面反射强度的一个指标，Cosθ越大，镜面反射越强烈。
		Cosθ = R·V / (|R| * |V|)，V是视线方向，从物体点P指向实现方向，可以由追踪射线D反向得到即V = -D，
		未知值只有R，因此计算R。

		考虑L和N的关系，L是光线方向，N是法向量，R是反射光线方向，R和L的夹角等于N和L的夹角。
				N
		|L \    |    /
		|   \   |   / R
		|    \  |  /
		|     \ | /   V
		|      \|/
		------------------
				P
		L在N上的投影为 L·N / |N|，由于N是单位向量，|N| = 1,则投影长度为 L·N。则L在N上的投影向量为 (L·N) * N
		由于L = L在N上的投影 + L在N上的垂直向量，L在N上的垂直向量 = L - (L·N) * N

		R反射光线方向 = L在N上的投影 + L在N上的垂直向量的相反向量（L在N上的垂直关于N对称）
		所以 R = (L·N) * N - (L - (L·N) * N) = 2(L·N) * N - L

		*/

		if (specular != -1)
		{
			Vector3D R = (2  * dot(L, normalVector)) * normalVector - L;
			float dotRV = dot(R, V);

			if (dotRV > 0)
				lightIntensity += light.intensity * pow(dotRV / (vectorLength(R) * vectorLength(V)), specular);
		}
		

	}

	return lightIntensity;
}

Easy3D::CloseRootAndSqhere Easy3D::Sence::closeSqereAndt(const Vector3D& origin, const Vector3D& direction, float t_min, float t_max)
{

	/*

球体上每一个点P满足 |P - C| = R，其中C为球心，R为半径。
R等于 点P和球心C构成的向量的模长。
P - C 记作向量 PC,向量的模长等于向量和自身的点积开平方。
则有 PC· PC = R^2
PC = P - C,追踪从点O发出的射线，方向为D,则点P可以表示为 P = O + tD,其中t为射线参数。
射线的P如果和球体的P相交，则有 |O + tD - C| = R,即 (O + tD - C)·(O + tD - C) = R^2
O - C是固定的向量，记作OC,则有 (OC + tD)·(OC + tD) = R^2
展开上述式子，得到 t^2(D·D) + 2t(OC·D) + (OC·OC - R^2) = 0
D·D是D的模长平方，记作a, OC·D是OC和D的点积，记作b, OC·OC - R^2是一个常数，记作c,则有 at^2 + bt + c = 0

求解该方程的根，使用求根公式 t = (-b ± √(b^2 - 4ac)) / 2a,其中判别式Δ = b^2 - 4ac。

球体和射线相交的条件是判别式Δ >= 0,如果Δ < 0，则射线和球体没有交点。

*/

	float closet = t_max;
	Sqhere closeShere;

	for (auto& sphere : spheres)
	{
		//判别是否有交点，无交点直接返回背景色,有交点返回球体颜色，并且剔除t<1的值
		Easy3D::Vector3D CO = origin - sphere.center;
		float a = dot(direction, direction);
		float b = dot(CO, direction) * 2;
		float c = dot(CO, CO) - sphere.radius * sphere.radius;
		float dis = b * b - 4 * a * c;

		if (dis < 0)
		{
			continue;
		}
		else {

			Root2 r = solvingQuadraticEquations(a, b, c);


			if (r.r1 > t_min && r.r1 < closet)
			{
				closet = r.r1;
				closeShere = sphere;
			}

			if ((r.r2 > t_min && r.r2 < closet))
			{

				closet = r.r2;
				closeShere = sphere;

			}

		}

	}
	return CloseRootAndSqhere(closet, closeShere);
}

float Easy3D::vectorLength(const Vector3D& v)
{
	return sqrt(vectorLengthSquared(v));
}

float Easy3D::vectorLengthSquared(const Vector3D& v)
{
	return v.x * v.x + v.y * v.y + v.z * v.z;
}

Easy3D::Vector3D Easy3D::normalize(const Vector3D& v)
{
	float length = vectorLength(v);
	return Easy3D::Vector3D(v.x / length, v.y / length, v.z / length);
}


float Easy3D::dot(const Easy3D::Vector3D& a, const Easy3D::Vector3D& b)
{
	return a.x * b.x + a.y * b.y + a.z * b.z;
}

Easy3D::Vector3D Easy3D::cross(const Easy3D::Vector3D& a, const Easy3D::Vector3D& b)
{
	return Vector3D(a.y * b.z - a.z * b.y ,a.z * b.x - a.x * b.z ,a.x * b.y - a.y * b.x );
}

Easy3D::Vector3D Easy3D::reflectRey(const Vector3D& L, const Vector3D& N)
{
	return Vector3D(2 * dot(L, N) * N - L);
}

Easy3D::Root2 Easy3D::solvingQuadraticEquations(float a, float b, float c)
{
	float dis = b * b - 4 * a * c;
	return Root2( ( - b + sqrt(dis)) / (2 * a), ( - b - sqrt(dis)) / (2 * a));
}
