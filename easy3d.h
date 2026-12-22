#pragma once

#include <stdint.h>
#include <cstdlib>
#include <vector>
#include <Windows.h>

namespace Easy3D
{
	struct Vector3D {
		Vector3D(float x = 0, float y = 0, float z = 0) : x(x), y(y), z(z) {}
		float x;
		float y;
		float z;
		Vector3D operator+(const Vector3D& other) const {
			return Vector3D(x + other.x, y + other.y, z + other.z);
		}

		Vector3D operator-(const Vector3D& other) const{
			return Vector3D(x - other.x, y - other.y, z - other.z);
		}

		Vector3D operator*(float scalar) const {
			return Vector3D(x * scalar, y * scalar, z * scalar);
		}
	};

	inline Vector3D operator*(const float scalar, const Vector3D& other)
	{
		return other * scalar;
	}

	struct Point3D{
		Point3D(float x = 0, float y = 0, float z = 0) : x(x), y(y), z(z) {}
		float x;
		float y;
		float z;
	};

	struct Root2 {
		Root2(float r1 = 0, float r2 = 0) : r1(r1), r2(r2) {}
		float r1;
		float r2;
	};
	
	

	union ColorRGBA
	{
		ColorRGBA(uint8_t r = 0, uint8_t g = 0, uint8_t b = 0, uint8_t a = 255) : R(r), G(g), B(b), A(a) {}
		struct {
			uint8_t B;
			uint8_t G;
			uint8_t R;
			uint8_t A;
		};
		uint32_t color;

		ColorRGBA operator*(const float scalar) const
		{
			return ColorRGBA(uint8_t(min(255, R * scalar)),
				uint8_t(min(255, G * scalar)),
				uint8_t(min(255, B * scalar)),A);
		};
		ColorRGBA operator+(const ColorRGBA& other)const
		{
			return ColorRGBA(uint8_t(min(255, R + other.R)),
				uint8_t(min(255, G + other.G)),
				uint8_t(min(255, B + other.B)),
				uint8_t(min(255, A + other.A)));
		}

	};

	struct Light {
		enum LightType { AMBIENT, POINT, DIRECTIONAL };
		Light(LightType type = AMBIENT, float intensity = 0, Vector3D direction = Vector3D())
			: type(type){

			switch (type)
			{
			case Easy3D::Light::AMBIENT:
				this->intensity = intensity;
				break;
			case Easy3D::Light::POINT:
				this->intensity = intensity;
				this->direction = direction;
				break;
			case Easy3D::Light::DIRECTIONAL:
				this->intensity = intensity;
				this->direction = direction;
				break;
			default:
				break;
			}
		}
		LightType type;
		float intensity;
		union {
			Vector3D position;
			Vector3D direction;
		};
	};



	struct Sqhere
	{
		Sqhere(Vector3D c = { 0,0,0 }, float r = 0, int s = 0,float rf = 0, ColorRGBA col = {0,0,0,0}) : center(c), 
			radius(r), specular(s), reflect(rf), color(col) {}
		Vector3D center;
		float radius;
		int specular; //¾µ·´ÏµÊý
		float reflect;
		ColorRGBA color;
	};

	class Canvas
	{
	public:
		Canvas(int width = 0, int height = 0, void* frameBuffer = nullptr) :
			width(width), height(height), pixels(frameBuffer) {
			if (frameBuffer)memset(frameBuffer, 0, width * height * 4);
		}
		void canvasToViewport(Vector3D& d,int x,int y);
		void putpixel(int x, int y, const ColorRGBA& color);

	public:
		int width;
		int height;
	private:
		void* pixels;
	};


	struct CloseRootAndSqhere
	{
		CloseRootAndSqhere(float t = 0, Sqhere s = Sqhere()) : t(t), s(s) {}
		float t;
		Sqhere s;
	};

	class Sence
	{
	public:
		Sence();
		Easy3D::ColorRGBA traceRay(const Vector3D& origin, const Vector3D& direction, float t_min, float t_max,int raytraceDepth);
		float computeLight(const Vector3D& pix ,const int specular,const Vector3D& D, const Vector3D& normalVector);

	private:
		CloseRootAndSqhere closeSqereAndt(const Vector3D& origin, const Vector3D& direction,float t_min, float t_max);

	public:
		std::vector<Sqhere> spheres;
		std::vector<Light> lights;

	};

	class RayTraceRender
	{
	public:
		RayTraceRender(Easy3D::Sence* sence = nullptr, Easy3D::Canvas* canvas = nullptr) : sence(sence), canvas(canvas) {}
		~RayTraceRender() {}
		void addSence(Easy3D::Sence* sence) { this->sence = sence; }
		void addCanvas(Easy3D::Canvas* canvas) { this->canvas = canvas; }
	public:
		void render();
	private:
		Easy3D::Sence* sence;
		Easy3D::Canvas* canvas;

	};


	float vectorLength(const Vector3D& v);
	float vectorLengthSquared(const Vector3D& v);
	Vector3D normalize(const Vector3D& v);
	float dot(const Vector3D& a, const Vector3D& b);
	Vector3D cross(const Vector3D& a, const Vector3D& b);
	Root2 solvingQuadraticEquations(float a,float b,float c);
	Vector3D reflectRey(const Vector3D& L, const Vector3D& N);


}





LRESULT CALLBACK WndProcDef(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);



class Easy3DApp
{
public:
	static LRESULT CALLBACK WndProcThunk(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
	{
		Easy3DApp* app = reinterpret_cast<Easy3DApp*>(GetWindowLongPtr(hWnd, GWLP_USERDATA));
		return app->handleMessage(message, wParam, lParam);
	}

public:
	Easy3DApp(int width, int height, const wchar_t* title);
	~Easy3DApp();

	void run();

private:

	LRESULT handleMessage(UINT message, WPARAM wParam, LPARAM lParam);

	void initWindow(int width, int height, const wchar_t* title);
	void updateWindow();

private:
	Easy3D::Canvas* canvas;
	Easy3D::Sence* sence;
	Easy3D::RayTraceRender* render;
	int width;
	int height;
	HWND hWnd;
	HDC memDC;


};