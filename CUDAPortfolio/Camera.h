#pragma once

#include "Ray.h"


//자유 시점 카메라
//Lookfrom -> 카메라 위치
//lookat -> 바라보는 지점
//vup->월드의 업 벡터
//vfov-> 수직 시야각
//aspect-> 가로/세로 비율




class Camera
{
public:
	__device__ Camera()
	{
		mLowerLeftCorner = Vector3(-2.0, -1.0, -1.0);
		mHorizontal = Vector3(4.0, 0.0, 0.0);
		mVertical = Vector3(0.0, 2.0, 0.0);
		mOrigin = Vector3(0.0, 0.0, 0.0);

	}


	__device__ Camera(
		Point3 lookfrom,
		Point3 lookat,
		Vector3 vup,
		double vfov,
		double aspect
	)
	{
		//vfov를 라디안으로 변환하여 뷰높이 계산
		double theta = vfov * 3.14159265358979323846 / 180.0;
		double halfHeight = tan(theta / 2.0);
		double halfWidth = aspect * halfHeight;

		//카메라 좌표계 기저 벡터
		mW = UnitVector(lookfrom - lookat);
		mU = UnitVector(Cross(vup, mW));
		mV = Cross(mW, mU);

		mOrigin = lookfrom;
		mLowerLeftCorner = mOrigin - halfWidth * mU - halfHeight * mV - mW;
		mHorizontal = 2.0 * halfWidth * mU;
		mVertical = 2.0 * halfHeight * mV;


	}

	__device__ Ray GetRay(double u, double v) const
	{
		return Ray(mOrigin,
			mLowerLeftCorner + u * mHorizontal + v * mVertical - mOrigin);

	}
private:
	Vector3 mOrigin;
	Vector3 mLowerLeftCorner;
	Vector3 mHorizontal;
	Vector3 mVertical;
	Vector3 mW;
	Vector3 mU;
	Vector3 mV;
};