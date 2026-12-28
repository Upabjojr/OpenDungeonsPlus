#version 330  core
#extension GL_ARB_separate_shader_objects : enable
uniform float cNearClipDistance;
uniform float cFarClipDistance;
layout (location = 9 )  in vec3 oViewPos;
out vec4 color;

void main()
{
	float clipDistance = cFarClipDistance - cNearClipDistance;
	float intensity = (length(oViewPos) - cNearClipDistance) / clipDistance;
	color = vec4(intensity,intensity,intensity,1.0);
}
