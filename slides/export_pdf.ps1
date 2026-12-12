# Export slides/*.pptx to PDF next to it (needs PowerPoint). -Png DIR also saves slide images.
# No Korean literals here: Windows PowerShell 5.1 reads BOM-less scripts as ANSI.
param([string]$Png = "")
$dir = Split-Path -Parent $MyInvocation.MyCommand.Path
$pptx = (Get-ChildItem -Path $dir -Filter *.pptx | Select-Object -First 1).FullName
$pdf = [System.IO.Path]::ChangeExtension($pptx, ".pdf")
$pp = New-Object -ComObject PowerPoint.Application
$p = $pp.Presentations.Open($pptx, $true, $false, $false)
$p.SaveAs($pdf, 32)  # 32 = ppSaveAsPDF
if ($Png) { $p.Export($Png, "PNG", 1280, 720) }
$p.Close()
$pp.Quit()
Write-Output $pdf
