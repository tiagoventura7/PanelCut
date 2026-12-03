#pragma once
// Corpo do fragment shader do PanelCut.
// O ffglquickstart junta-lhe à frente: #version, fragColor, resolution, time,
// i_uv, inputTexture e um "uniform" por cada parâmetro registado no plugin.
//
// Todas as medidas estão em fracções da ALTURA do frame, por isso o layout é
// igual no preview e no output final, seja qual for a resolução.

static const char* kPanelCutFragment = R"GLSL(
uniform vec2 maxUV;

// ---------------------------------------------------------------- utilidades
float hash11( float n )
{
	return fract( sin( n * 127.1 + 311.7 ) * 43758.5453123 );
}
float hash21( float a, float b )
{
	return fract( sin( a * 12.9898 + b * 78.233 ) * 43758.5453123 );
}

float sdBox( vec2 p, vec2 b, float r )
{
	r       = min( r, min( b.x, b.y ) );
	vec2 q  = abs( p ) - b + r;
	return length( max( q, 0.0 ) ) + min( max( q.x, q.y ), 0.0 ) - r;
}
// aproximação de distância a uma elipse (boa o suficiente para contornos finos)
float sdEllipse( vec2 p, vec2 r )
{
	float k0 = length( p / r );
	float k1 = length( p / ( r * r ) );
	return k0 < 1e-5 ? -min( r.x, r.y ) : k0 * ( k0 - 1.0 ) / k1;
}
float sdRhombus( vec2 p, vec2 b )
{
	p        = abs( p );
	float h  = clamp( ( -2.0 * ( p.x * b.x - p.y * b.y ) + b.x * b.x - b.y * b.y ) / dot( b, b ), -1.0, 1.0 );
	float d  = length( p - 0.5 * b * vec2( 1.0 - h, 1.0 + h ) );
	return d * sign( p.x * b.y + p.y * b.x - b.x * b.y );
}
float sdTriangleIso( vec2 p, vec2 q ) // q = (meia largura, altura), vértice em cima
{
	p.y      = -p.y + q.y * 0.5; // centrar
	p.x      = abs( p.x );
	vec2 a   = p - q * clamp( dot( p, q ) / dot( q, q ), 0.0, 1.0 );
	vec2 b   = p - q * vec2( clamp( p.x / q.x, 0.0, 1.0 ), 1.0 );
	float s  = -sign( q.y );
	vec2 d   = min( vec2( dot( a, a ), s * ( p.x * q.y - p.y * q.x ) ),
	                vec2( dot( b, b ), s * ( p.y - q.y ) ) );
	return -sqrt( d.x ) * sign( d.y );
}
// arco: rectângulo com meio-círculo no topo
float sdArch( vec2 p, vec2 b )
{
	float rr  = min( b.x, b.y * 2.0 );  // altura da cúpula (semicírculo se o painel for alto)
	float yc  = b.y - rr;              // linha onde a cúpula começa
	if( p.y > yc )
		return max( sdEllipse( p - vec2( 0.0, yc ), vec2( b.x, rr ) ), -b.y - p.y );
	// abaixo da cúpula: caixa prolongada para cima, para não haver "costura" na junção
	float topY = yc + rr;
	return sdBox( p - vec2( 0.0, ( topY - b.y ) * 0.5 ), vec2( b.x, ( topY + b.y ) * 0.5 ), 0.0 );
}

float shapeDist( int shape, vec2 p, vec2 halfSize )
{
	if( shape == 5 ) // círculo / rectângulo de cantos arredondados
		return sdBox( p, halfSize, clamp( CircleRound, 0.0, 1.0 ) * min( halfSize.x, halfSize.y ) );
	if( shape == 0 ) return sdArch( p, halfSize );
	if( shape == 1 ) return sdBox( p, halfSize, Roundness * min( halfSize.x, halfSize.y ) );
	if( shape == 2 ) return sdEllipse( p, halfSize );
	if( shape == 3 ) return sdRhombus( p, halfSize );
	return sdTriangleIso( p, vec2( halfSize.x, halfSize.y * 2.0 ) );
}

float ease( float t )
{
	t = clamp( t, 0.0, 1.0 );
	return t * t * ( 3.0 - 2.0 * t );
}

// ---------------------------------------------------------------- main
void main()
{
	vec2 uv     = i_uv / maxUV;               // 0..1 no frame
	float aspect = resolution.x / max( resolution.y, 1.0 );
	vec2 P      = vec2( uv.x * aspect, uv.y ); // em unidades de altura
	float px    = 1.0 / max( resolution.y, 1.0 );

	vec4 src = texture( inputTexture, i_uv );

	// --- fundo
	int bgMode = int( Background + 0.5 );
	vec4 bg    = bgMode == 0 ? vec4( 0.0, 0.0, 0.0, 1.0 )
	           : bgMode == 1 ? vec4( 0.0 )
	                         : vec4( src.rgb * Dim, src.a );

	// --- grelha de painéis
	int   N     = max( int( Count + 0.5 ), 1 );
	float Nf    = float( N );
	float W     = Width * aspect;
	float left  = ( aspect - W ) * 0.5;
	float slot  = W / Nf;
	float fi    = floor( ( P.x - left ) / slot );
	if( fi < 0.0 || fi >= Nf )
	{
		fragColor = bg;
		return;
	}

	// --- altura deste painel
	float sd    = floor( Seed + 0.5 );
	float r     = hash21( fi, sd );
	float h     = Height * mix( 1.0, 0.2 + 0.8 * r, N > 1 ? HeightVar : 0.0 ); // com 1 painel não há variação
	h          *= 1.0 + Wobble * 0.5 * sin( time * Speed * 6.2831853 + hash21( fi, sd + 17.0 ) * 6.2831853 );
	h           = clamp( h, 0.0, 1.0 );

	// --- reveal escalonado
	float order;
	int ord = int( Order + 0.5 );
	float mid = ( Nf - 1.0 ) * 0.5;
	if( ord == 0 )      order = Nf > 1.0 ? fi / ( Nf - 1.0 ) : 0.0;            // esquerda → direita
	else if( ord == 1 ) order = Nf > 1.0 ? 1.0 - fi / ( Nf - 1.0 ) : 0.0;      // direita → esquerda
	else if( ord == 2 ) order = mid > 0.0 ? abs( fi - mid ) / mid : 0.0;       // centro → fora
	else if( ord == 3 ) order = mid > 0.0 ? 1.0 - abs( fi - mid ) / mid : 0.0; // fora → centro
	else                order = hash21( fi, sd + 101.0 );                       // aleatório
	float S    = clamp( Stagger, 0.0, 0.98 );
	float prog = ease( ( Reveal - order * S ) / ( 1.0 - S ) );

	int style   = int( Style + 0.5 );
	float alphaK = 1.0;
	float scaleK = 1.0;
	if( style == 0 )      h *= prog;         // subir
	else if( style == 1 ) alphaK = prog;     // fade
	else                  scaleK = prog;     // escala

	// --- caixa do painel (unidades de altura)
	float pw   = slot * ( 1.0 - clamp( Gap, 0.0, 0.95 ) );
	float cx   = left + ( fi + 0.5 ) * slot;
	int align  = int( Align + 0.5 );
	// o painel cresce a partir da âncora (base, centro ou topo)
	float y0   = align == 0 ? 0.0 : align == 1 ? 0.5 - h * 0.5 : 1.0 - h;
	vec2 c    = vec2( cx, y0 + h * 0.5 );
	vec2 halfS = vec2( pw, h ) * 0.5 * scaleK;

	int shape  = int( Shape + 0.5 );
	if( shape == 5 )
	{
		// Circle Box = Square: caixa quadrada com o lado mais curto do painel, assente na âncora.
		// Circle Box = Fill Panel: ocupa o painel todo (ex.: Count 1 = vídeo com cantos arredondados)
		if( int( CircleBox + 0.5 ) == 0 )
		{
			float sq = min( halfS.x, halfS.y );
			c.y     += align == 0 ? sq - halfS.y : align == 2 ? halfS.y - sq : 0.0;
			halfS    = vec2( sq );
		}
	}

	if( halfS.x <= 0.0 || halfS.y <= 0.0 )
	{
		fragColor = bg;
		return;
	}

	vec2 lp    = P - c;
	if( align == 2 ) lp.y = -lp.y; // painéis pendurados no topo ficam virados para baixo
	float d    = shapeDist( shape, lp, halfS );
	float aa   = px * ( 0.75 + Softness * 40.0 );
	float mask = 1.0 - smoothstep( -aa, aa, d );

	// --- de onde vem a imagem
	int fit = int( Fit + 0.5 );
	vec2 tuv = uv;
	if( fit == 1 )
	{
		// cada painel mostra o frame inteiro (cover, sem deformar)
		vec2 local = ( P - c ) / ( halfS * 2.0 ); // -0.5..0.5
		float boxA = halfS.x / halfS.y;
		vec2 k     = boxA > aspect ? vec2( 1.0, aspect / boxA ) : vec2( boxA / aspect, 1.0 );
		tuv        = local * k + 0.5;
	}
	else if( fit == 2 )
	{
		// fatia vertical i do vídeo, esticada à altura do painel
		vec2 local = ( P - c ) / ( halfS * 2.0 ) + 0.5;
		tuv        = vec2( ( fi + clamp( local.x, 0.0, 1.0 ) ) / Nf, clamp( local.y, 0.0, 1.0 ) );
	}
	vec4 col = fit == 0 ? src : texture( inputTexture, clamp( tuv, 0.0, 1.0 ) * maxUV );

	mask *= alphaK;
	vec4 outC = mix( bg, col, mask );

	// --- contorno (por dentro da borda)
	float th = Outline * 0.05;
	if( th > 0.0 )
	{
		float ol = ( 1.0 - smoothstep( -aa, aa, d ) ) * smoothstep( -th - aa, -th + aa, d ) * alphaK;
		float oa = ol * OutlineColor.a;
		outC.rgb = mix( outC.rgb, OutlineColor.rgb, oa );
		outC.a   = max( outC.a, oa );
	}

	fragColor = outC;
}
)GLSL";
