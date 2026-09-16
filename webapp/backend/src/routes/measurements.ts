import { Router } from "express";
import { prisma } from "../db/client";
import { computeDerivedMetrics } from "../services/derivedMetrics";

const MEDICATION_STATES = ["sin_levodopa", "post_levodopa"] as const;

const NUMERIC_FIELDS = [
  "conNum",
  "timerMedicionMs",
  "conXMinuto",
  "peakMax",
  "promedioPeaks",
  "yyn",
  "promedioLthMs",
  "promedioBtwMs",
  "thresh",
] as const;

// Mounted at /api/patients/:patientId/measurements
export const measurementsForPatientRouter = Router({ mergeParams: true });

measurementsForPatientRouter.get("/", async (req, res) => {
  const { patientId } = req.params as { patientId: string };

  const measurements = await prisma.measurement.findMany({
    where: { patientId },
    orderBy: { measuredAt: "desc" },
    select: {
      id: true,
      patientId: true,
      sequenceNumber: true,
      medicationState: true,
      measuredAt: true,
      location: true,
      notes: true,
      status: true,
      conNum: true,
      timerMedicionMs: true,
      conXMinuto: true,
      peakMax: true,
      promedioPeaks: true,
      yyn: true,
      promedioLthMs: true,
      promedioBtwMs: true,
      thresh: true,
      amplitudeDecrementPct: true,
      durationDecrementPct: true,
      durationCvPct: true,
      peakToBaseRatio: true,
      iemg: true,
      createdAt: true,
    },
  });

  res.json(measurements);
});

measurementsForPatientRouter.post("/", async (req, res) => {
  const { patientId } = req.params as { patientId: string };
  const body = req.body ?? {};

  const patient = await prisma.patient.findUnique({ where: { id: patientId } });
  if (!patient) {
    return res.status(404).json({ error: "Paciente no encontrado" });
  }

  if (!MEDICATION_STATES.includes(body.medicationState)) {
    return res.status(400).json({
      error: `medicationState debe ser uno de: ${MEDICATION_STATES.join(", ")}`,
    });
  }
  if (!body.measuredAt || Number.isNaN(Date.parse(body.measuredAt))) {
    return res.status(400).json({ error: "measuredAt debe ser una fecha válida" });
  }
  for (const field of NUMERIC_FIELDS) {
    if (typeof body[field] !== "number" || !Number.isFinite(body[field])) {
      return res.status(400).json({ error: `${field} debe ser un número válido` });
    }
  }
  const contractions = Array.isArray(body.contractions) ? body.contractions : [];
  for (const c of contractions) {
    if (
      typeof c.amplitude !== "number" ||
      typeof c.durationMs !== "number" ||
      !Number.isFinite(c.amplitude) ||
      !Number.isFinite(c.durationMs)
    ) {
      return res.status(400).json({ error: "Cada contracción necesita amplitude y durationMs numéricos" });
    }
  }

  const sequenceNumber = (await prisma.measurement.count({ where: { patientId } })) + 1;

  const rawSamples: number[] | null = Array.isArray(body.rawSamples) ? body.rawSamples : null;
  const derived = computeDerivedMetrics(contractions, rawSamples, body.yyn, body.peakMax, body.timerMedicionMs);

  const measurement = await prisma.measurement.create({
    data: {
      patientId,
      sequenceNumber,
      medicationState: body.medicationState,
      measuredAt: new Date(body.measuredAt),
      location: body.location?.trim() || null,
      notes: body.notes?.trim() || null,
      status: body.status === "aborted" ? "aborted" : "completed",
      conNum: body.conNum,
      timerMedicionMs: body.timerMedicionMs,
      conXMinuto: body.conXMinuto,
      peakMax: body.peakMax,
      promedioPeaks: body.promedioPeaks,
      yyn: body.yyn,
      promedioLthMs: body.promedioLthMs,
      promedioBtwMs: body.promedioBtwMs,
      thresh: body.thresh,
      amplitudeDecrementPct: derived.amplitudeDecrementPct,
      durationDecrementPct: derived.durationDecrementPct,
      durationCvPct: derived.durationCvPct,
      peakToBaseRatio: derived.peakToBaseRatio,
      iemg: derived.iemg,
      rawSamplesJson: rawSamples ? JSON.stringify(rawSamples) : null,
      contractions: {
        create: contractions.map((c: { amplitude: number; durationMs: number }, index: number) => ({
          sequenceIndex: index,
          amplitude: c.amplitude,
          durationMs: c.durationMs,
        })),
      },
    },
    include: { contractions: true },
  });

  res.status(201).json(measurement);
});

// Mounted at /api/measurements
export const measurementByIdRouter = Router();

measurementByIdRouter.get("/:id", async (req, res) => {
  const measurement = await prisma.measurement.findUnique({
    where: { id: req.params.id },
    include: { contractions: { orderBy: { sequenceIndex: "asc" } } },
  });

  if (!measurement) {
    return res.status(404).json({ error: "Medición no encontrada" });
  }

  res.json(measurement);
});

measurementByIdRouter.delete("/:id", async (req, res) => {
  const { id } = req.params;

  const existing = await prisma.measurement.findUnique({ where: { id } });
  if (!existing) {
    return res.status(404).json({ error: "Medición no encontrada" });
  }

  await prisma.$transaction([
    prisma.comparison.deleteMany({ where: { OR: [{ measurementAId: id }, { measurementBId: id }] } }),
    prisma.measurementContraction.deleteMany({ where: { measurementId: id } }),
    prisma.measurement.delete({ where: { id } }),
  ]);

  res.json({ ok: true });
});
