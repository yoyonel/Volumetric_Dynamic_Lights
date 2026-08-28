cmake_minimum_required(VERSION 3.15)
project(MathLib CXX)

set(MATHLIB_SRC
	MathLib.cpp
	MathLibFunc.cpp
	Matrix4.cpp
	Plane.cpp
	Quaternion.cpp
	Sphere.cpp
	Vector2.cpp
	Vector3.cpp
	Vector4.cpp
)

set(MATHLIB_H
	MathLibFunc.h
	MathLib.h
	Matrix4.h
	Plane.h
	Quaternion.h
	Sphere.h
	Vector2.h
	Vector3.h
	Vector4.h
)

add_library(
	MathLib
	${MATHLIB_SRC} 
	${MATHLIB_H}
)

target_include_directories(MathLib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})