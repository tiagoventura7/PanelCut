// PanelCut — efeito FFGL para Resolume (Windows e macOS)
// Recorta o vídeo em painéis geométricos animados, gerados em tempo real.
#include <FFGLSDK.h>
#include "PanelCutShader.h"

using namespace ffglqs;

class PanelCut : public Effect
{
public:
	PanelCut()
	{
		// --- Painéis
		Add( ParamOption::Create( "Shape", { { "Arch" }, { "Rect" }, { "Ellipse" }, { "Diamond" }, { "Triangle" }, { "Circle" } }, 0 ), "Shape", "Panels" );
		Add( ParamRange::CreateInteger( "Count", 5, { 1, 64 } ), "Count", "Panels" );
		Add( ParamRange::Create( "Height", 0.85f, { 0.0f, 1.0f } ), "Height", "Panels" );
		Add( ParamRange::Create( "HeightVar", 0.5f, { 0.0f, 1.0f } ), "Height Variation", "Panels" );
		Add( ParamRange::CreateInteger( "Seed", 1, { 0, 999 } ), "Seed", "Panels" );
		Add( ParamRange::Create( "Width", 0.9f, { 0.05f, 1.0f } ), "Width", "Panels" );
		Add( ParamRange::Create( "Gap", 0.2f, { 0.0f, 0.95f } ), "Gap", "Panels" );
		Add( ParamOption::Create( "Align", { { "Bottom" }, { "Center" }, { "Top" } }, 0 ), "Align", "Panels" );
		Add( ParamRange::Create( "Roundness", 0.0f, { 0.0f, 1.0f } ), "Roundness (Rect)", "Panels" );
		Add( ParamRange::Create( "Softness", 0.0f, { 0.0f, 1.0f } ), "Edge Softness", "Panels" );

		// --- Imagem
		Add( ParamOption::Create( "Fit", { { "Continuous" }, { "Per Panel" }, { "Slice" } }, 0 ), "Fit", "Image" );

		// --- Reveal / movimento
		Add( ParamRange::Create( "Reveal", 1.0f, { 0.0f, 1.0f } ), "Reveal", "Reveal" );
		Add( ParamOption::Create( "Order", { { "Left" }, { "Right" }, { "Center Out" }, { "Edges In" }, { "Random" } }, 0 ), "Reveal Order", "Reveal" );
		Add( ParamOption::Create( "Style", { { "Rise" }, { "Fade" }, { "Scale" } }, 0 ), "Reveal Style", "Reveal" );
		Add( ParamRange::Create( "Stagger", 0.7f, { 0.0f, 1.0f } ), "Stagger", "Reveal" );
		Add( ParamRange::Create( "Wobble", 0.0f, { 0.0f, 1.0f } ), "Wobble", "Reveal" );
		Add( ParamRange::Create( "Speed", 0.5f, { 0.0f, 4.0f } ), "Wobble Speed (Hz)", "Reveal" );

		// --- Visual
		Add( ParamRange::Create( "Outline", 0.0f, { 0.0f, 1.0f } ), "Outline", "Look" );
		AddHueColorParam( "OutlineColor" );
		SetParamDisplayName( (unsigned)params.size() - 4, "Outline Color", false );
		for( unsigned k = (unsigned)params.size() - 4; k < params.size(); ++k )
			SetParamGroup( k, "Look" );
		Add( ParamOption::Create( "Background", { { "Black" }, { "Transparent" }, { "Dimmed" } }, 0 ), "Background", "Look" );
		Add( ParamRange::Create( "Dim", 0.25f, { 0.0f, 1.0f } ), "Dim Amount", "Look" );

		// (no fim da lista para não mudar os índices dos parâmetros da v1.0.0)
		Add( ParamRange::Create( "CircleRound", 1.0f, { 0.0f, 1.0f } ), "Roundness (Circle)", "Panels" );

		Add( ParamOption::Create( "CircleBox", { { "Square" }, { "Fill Panel" } }, 0 ), "Circle Box", "Panels" );

		SetFragmentShader( kPanelCutFragment );
	}

	const char* GetShortName() override
	{
		static const char* sname = "PanelCut";
		return sname;
	}

private:
	template< typename T >
	void Add( std::shared_ptr< T > p, const char* displayName, const char* group )
	{
		AddParam( p );
		unsigned idx = (unsigned)params.size() - 1;
		SetParamDisplayName( idx, displayName, false );
		SetParamGroup( idx, group );
	}
};

static PluginInstance p = Effect::CreatePlugin< PanelCut >( [] {
	PluginInfo info( "TVPC", "PanelCut" );
	info.description  = "Recorta o video em paineis geometricos animados (arco, rect, elipse, losango, triangulo) com reveal, contorno e modos de fit.";
	info.about        = "PanelCut by Tiago Ventura";
	info.majorVersion = 1;
	info.minorVersion = 1;
	return info;
}() );
