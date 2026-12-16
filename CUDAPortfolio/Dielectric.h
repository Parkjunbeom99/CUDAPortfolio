#pragma once
#include "Material.h"

//유전체  유리 - 물등 투명한 재질
//스넬 법칙으로 굴절하고 전반사 시 반사

class Dielectric : public Material
{
public:
	__device__ Dielectric(double refractionIndex)
		:mRefractionIndex(refractionIndex)
	{

	}

	__device__ bool Scatter(const Ray& rayIn, const HitRecord& rec, Color& attenuation, Ray& scattered, curandState* randState)const override
	{
		attenuation = Color(1.0, 1.0, 1.0);

		//앞면이면 공기 -> 유리
		//뒷면-> 유리 -> 공기

		double refractionRatio = rec.bFrontface ? (1.0 / mRefractionIndex) : mRefractionIndex;

		Vector3 unitDirection = UnitVector(rayIn.Direction());

		//전반사 판정 -> sinTheta > 1.0이면 굴절 불가
		double cosTheta = fmin(Dot(-unitDirection, rec.normal), 1.0);
		double sinTheta = sqrt(1.0 - cosTheta * cosTheta);
		bool cannotRefract = refractionRatio * sinTheta > 1.0;

		Vector3 direction;
		if (cannotRefract || Reflectance(cosTheta, refractionRatio) > (double)curand_uniform(randState))
		{
			// 전반사 또는 Schlick 확률에 의한 반사
			direction = Reflect(unitDirection, rec.normal);
		}
		else
		{
			// 스넬의 법칙에 의한 굴절
			direction = Refract(unitDirection, rec.normal, refractionRatio);
		}

		scattered = Ray(rec.p, direction);
		return true;

	}

private:
	//굴절률
	double mRefractionIndex;


	__device__ static double Reflectance(double cosine, double refractionIndex)
	{
		double r0 = (1.0 - refractionIndex) / (1.0 + refractionIndex);
		r0 = r0 * r0;
		return r0 + (1.0 - r0) * pow(1.0 - cosine, 5.0);
	}
};