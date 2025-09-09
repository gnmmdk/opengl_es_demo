precision mediump float;
varying vec2 v_texPosition;
uniform sampler2D sampler_y;
uniform sampler2D sampler_u;
uniform sampler2D sampler_v;
void main() {
    float y,u,v;
//在标准的YUV420格式中：
//
//Y分量：表示亮度，范围是 [0, 1]（对应8位时是0-255）
//U分量：表示色度，范围是 [-0.5, 0.5]（对应8位时是0-255，但中心值是128）
//V分量：表示色度，范围是 [-0.5, 0.5]（对应8位时是0-255，但中心值是128）
    y = texture2D(sampler_y,v_texPosition).r;
    u = texture2D(sampler_u,v_texPosition).r- 0.5;
    v = texture2D(sampler_v,v_texPosition).r- 0.5;

    vec3 rgb;
//    yuv---> rgb     固定代码
    rgb.r = y + 1.403 * v;
    rgb.g = y - 0.344 * u - 0.714 * v;
    rgb.b = y + 1.770 * u;

    gl_FragColor = vec4(rgb,1);
}
