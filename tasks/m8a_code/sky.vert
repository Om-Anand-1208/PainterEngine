#version 450
layout(location=0) out vec2 ndc;
void main(){
    // Vulkan viewport y follows the existing projection's inverted Y.
    ndc=vec2((gl_VertexIndex==1)?3.0:-1.0,(gl_VertexIndex==2)?3.0:-1.0);
    gl_Position=vec4(ndc,1.0,1.0);
}
